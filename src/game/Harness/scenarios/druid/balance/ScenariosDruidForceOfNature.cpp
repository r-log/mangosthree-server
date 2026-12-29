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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellScriptQueries.h"

#include "entities/unit/CharmInfo.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidForceOfNature.cpp
 * @brief Force of Nature's treants: how many, their numbers and the spell power they follow (2450); whom they fight and
 * when they go (2451); the haste and crit they take from him (3730);
 * the area damage his summons take (3732); a raid haste buff of their own beside a weaker one of his (3858); their
 * command bar (3874).
 */

namespace Harness
{
    namespace
    {
        /// What the two scenarios share: the cast at a spot and the treants it made, guardians or a pet.
        class DruidTreantScenario : public DruidProofScenario
        {
        public:
            DruidTreantScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kForceOfNature = 33831;
            static constexpr uint32 kTreant = 1964;
            static constexpr uint32 kCamelHealth = 50000000;

            bool TakesDamage() const override { return true; }      // he fights a creature

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33831: 49 fields, fnv 01451981
{ 33831, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1964 }, { "eff0.EffectMiscValue_1", 3097 }, { "eff0.ImplicitTarget_0", 8 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 7 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void Summon(Player& p, float x, float y)
            {
                p.CastSpell(x, y, Ground(x, y, P0.z), kForceOfNature, true);
            }

            /// His living treants, whether guardians or the pet of his pet slot.
            static std::vector<Pet*> Treants(Player& p)
            {
                std::vector<Pet*> found;
                p.CallForAllControlledUnits([&found](Unit* unit)
                {
                    Pet* pet = unit->GetEntry() == kTreant && unit->IsAlive()
                                   ? unit->GetMap()->GetPet(unit->GetObjectGuid()) : NULL;
                    if (pet)
                    {
                        found.push_back(pet);
                    }
                }, CONTROLLED_PET | CONTROLLED_GUARDIANS);
                return found;
            }

            static void Sturdy(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }
        };

        /**
         * S2450 `druid-force-of-nature`: his nature spell power staged to 8000, Force of Nature (33831, triggered) at
         * the Camel; then his spell power raised to 10000.
         *
         * `treants=<n>,slot=<yes|no>,numbers=<yes|no>,live=<yes|no>`: the treants 1.5 s after the cast, whether his pet
         * slot is used, whether each is level 85 with 23416 health, a swing of 1724 ms and 5492 attack power (932 and
         * 0.57 of 8000), and whether each then has 6632 (932 and 0.57 of 10000). OK at
         * `treants=3,slot=no,numbers=yes,live=yes`. BUG where one treant is his pet: `treants=1,slot=yes,numbers=no,
         * live=no`.
         */
        class DruidForceOfNature : public DruidTreantScenario
        {
        public:
            DruidForceOfNature() : DruidTreantScenario("druid-force-of-nature", 2450, "druidForceOfNature") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(2500, 1500), WaitRead(2000, 1500) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Sturdy(*camel);
                        m_staged = StageSpellPower(*p, 8000);
                        Summon(*p, camel->Where().X(), camel->Where().Y());
                    }
                    else
                    {
                        m_raised = StageSpellPower(*p, 10000);
                    }
                    return;
                }
                std::vector<Pet*> const treants = Treants(*p);
                if (k == 0)
                {
                    m_count = treants.size();
                    m_slot = p->GetPet() != NULL;
                    m_numbers = !treants.empty();
                    for (Pet* treant : treants)
                    {
                        uint32 const swing = uint32(treant->GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                        int32 const power = treant->GetInt32Value(UNIT_FIELD_ATTACK_POWER);
                        m_numbers = m_numbers && treant->getLevel() == 85 && treant->GetMaxHealth() == 23416 &&
                                    swing == 1724 && power == 5492;
                        m_rec.Note("treant: level " + std::to_string(treant->getLevel()) + ", health " +
                                   std::to_string(treant->GetMaxHealth()) + ", swing " + std::to_string(swing) +
                                   ", attack power " + std::to_string(power));
                    }
                }
                else
                {
                    m_live = !treants.empty();
                    for (Pet* treant : treants)
                    {
                        int32 const power = treant->GetInt32Value(UNIT_FIELD_ATTACK_POWER);
                        m_live = m_live && power == 6632;
                        m_rec.Note("treant: attack power " + std::to_string(power) + " at 10000 spell power");
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_raised)
                {
                    return "INVALID(his spell power could not be staged)";
                }
                std::string const value = "treants=" + std::to_string(m_count) + ",slot=" + Word(m_slot) +
                                          ",numbers=" + Word(m_numbers) + ",live=" + Word(m_live);
                bool const ok = value == "treants=3,slot=no,numbers=yes,live=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "three guardians with no pet slot, their attack power following his spell power)";
            }

        private:
            bool m_staged = false;
            bool m_raised = false;
            bool m_slot = false;
            bool m_numbers = false;
            bool m_live = false;
            size_t m_count = 0;
        };

        /**
         * S2451 `druid-treants-serve`: Force of Nature at a spot behind him, away from both Camels; he attacks the
         * first; it dies, a second later he attacks the second; then the second Camel kills him.
         *
         * `idle=<n>,assist=<n>,next=<n>,death=<n>`: the treants with a victim before he attacks, those on the first
         * Camel 2 s after he does, those on the second 2 s after the change, and those living 1 s after his death.
         * OK at `idle=0,assist=3,next=3,death=0`. BUG where the one treant is a defensive pet, which takes only a unit
         * that attacks him: `idle=0,assist=0,next=0,death=0`.
         */
        class DruidTreantsServe : public DruidTreantScenario
        {
        public:
            DruidTreantsServe() : DruidTreantScenario("druid-treants-serve", 2451, "druidTreantsServe") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 2.0f) };
            }

            bool Dies() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(3000, 2000), WaitRead(3000, 2000), WaitRead(3000, 2000), WaitRead(2000, 1000) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || st.targets.size() < 2 || !Mark(st, k, atRead))
                {
                    return;
                }
                Creature* second = Get(st.targets[1]);
                if (!second)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Sturdy(*camel);
                        Sturdy(*second);
                        Summon(*p, P0.x - kBehindYards, P0.y);
                    }
                    else if (k == 1)
                    {
                        p->Combat().Attack(camel, true);
                    }
                    else if (k == 2)
                    {
                        p->Combat().Attack(second, true);
                    }
                    else
                    {
                        second->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL,
                                                    NULL, false);
                        m_died = !p->IsAlive();
                    }
                    return;
                }
                std::vector<Pet*> const treants = Treants(*p);
                uint32 fighting = 0;
                for (Pet* treant : treants)
                {
                    Unit const* victim = treant->getVictim();
                    Unit const* wanted = k == 0 ? victim : k == 1 ? camel : second;
                    fighting += victim && victim == wanted ? 1u : 0u;
                }
                if (k < 3)
                {
                    m_fighting[k] = fighting;
                    m_summoned = m_summoned || !treants.empty();
                    if (k == 1)
                    {
                        camel->SetHealth(0);
                        camel->SetDeathState(JUST_DIED);
                    }
                }
                else
                {
                    m_living = treants.size();
                    p->ResurrectPlayer(1.0f);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_summoned || !m_died)
                {
                    return "INVALID(no treant, or he did not die)";
                }
                std::string const value = "idle=" + std::to_string(m_fighting[0]) +
                                          ",assist=" + std::to_string(m_fighting[1]) +
                                          ",next=" + std::to_string(m_fighting[2]) +
                                          ",death=" + std::to_string(m_living);
                bool const ok = value == "idle=0,assist=3,next=3,death=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "they fight what he fights, nothing before that, and go when he dies)";
            }

        private:
            static constexpr float kBehindYards = 8.0f;

            bool m_summoned = false;
            bool m_died = false;
            uint32 m_fighting[3] = { 0, 0, 0 };
            size_t m_living = 0;
        };
    }

    namespace
    {
        /**
         * S3730 `druid-treants-haste-crit`: Berserking (26297, +20% haste on him alone) put on him by call, Force of Nature
         * at the Camel; then Bloodlust (2825) on him and his nature spell crit set to 40 by call; then Force of Nature
         * again, so that the new treants are called after the Bloodlust.
         *
         * `swing=<a>/<b>/<c>,crit=<own>/<a>/<b>/<c>`: a treant's swing field and its chance to crit the Camel in percent
         * at each step (the third step reads the treants that hold no Bloodlust). OK at swing 1437/1105/1437 (1724 by
         * 1.2; by 1.3 once more from the treant's own Bloodlust; the owner's alone again) and crit 5 plus his at each step.
         * BUG where no treant takes his haste or crit: swing 1724/1724/1724, crit 5 throughout.
         */
        class DruidTreantsHasteCrit : public DruidTreantScenario
        {
        public:
            DruidTreantsHasteCrit() : DruidTreantScenario("druid-treants-haste-crit", 3730, "druidTreantsHasteCrit") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1500), WaitRead(2500, 1500), WaitRead(2500, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                uint32 const critField = PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_NATURE;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Sturdy(*camel);
                        PutAura(p, kBerserking);
                        Summon(*p, camel->Where().X(), camel->Where().Y());
                    }
                    else if (k == 1)
                    {
                        p->CastSpell(p, kBloodlust, true);
                        p->SetFloatValue(critField, 40.0f);
                    }
                    else
                    {
                        p->RemoveAllSpellCooldown();
                        Summon(*p, camel->Where().X(), camel->Where().Y());
                    }
                    return;
                }
                for (Pet* treant : Treants(*p))
                {
                    if (k == 2 && treant->Auras().HasAura(kBloodlust))
                    {
                        continue;
                    }
                    m_swing[k] = uint32(treant->GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                    m_crit[k] = int32(treant->Combat().GetUnitCriticalChance(BASE_ATTACK, camel) + 0.5f);
                    m_rec.Note("treant: swing " + std::to_string(m_swing[k]) + ", crit " + std::to_string(m_crit[k]) +
                               ", Bloodlust " + Word(treant->Auras().HasAura(kBloodlust)) + ", his crit " +
                               std::to_string(int32(p->GetFloatValue(critField))));
                }
                if (k == 0)
                {
                    m_own = int32(p->GetFloatValue(critField));
                }
                if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kBloodlust);
                    p->Auras().RemoveAurasDueToSpell(kSated);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "swing=" + std::to_string(m_swing[0]) + "/" + std::to_string(m_swing[1]) + "/" +
                                          std::to_string(m_swing[2]) + ",crit=" + std::to_string(m_own) + "/" +
                                          std::to_string(m_crit[0]) + "/" + std::to_string(m_crit[1]) + "/" +
                                          std::to_string(m_crit[2]);
                bool const ok = m_swing[0] == 1437 && m_swing[1] == 1105 && m_swing[2] == 1437 &&
                                m_crit[0] == 5 + m_own && m_crit[1] == 45 && m_crit[2] == 45;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "treants take his melee haste and nature spell crit live, a raid haste buff once)";
            }

        private:
            static constexpr uint32 kBerserking = 26297;
            static constexpr uint32 kBloodlust = 2825;
            static constexpr uint32 kSated = 57724;

            uint32 m_swing[3] = { 0, 0, 0 };
            int32 m_crit[3] = { 0, 0, 0 };
            int32 m_own = 0;
        };
    }

    namespace
    {
        /**
         * S3858 `aura-guardian-haste-with-the-raids`: the druid's Force of Nature treants; then Unholy Frenzy (49016,
         * 20%) put on him by call and Bloodlust (2825, 30%) cast, which reaches them too; then the treants' own
         * Bloodlust taken off.
         *
         * `swing=<a>/<b>/<c>`: a treant's swing field at each step. OK at 1724/1326/1437: its plain swing; by its own
         * Bloodlust alone, his Frenzy of the same group adding nothing; by his Frenzy.
         */
        class DruidTreantsRaidHaste : public DruidTreantScenario
        {
        public:
            DruidTreantsRaidHaste()
                : DruidTreantScenario("aura-guardian-haste-with-the-raids", 3858, "guardianRaidHaste") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1500), WaitRead(2500, 1500), WaitRead(2500, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Sturdy(*camel);
                        Summon(*p, camel->Where().X(), camel->Where().Y());
                    }
                    else if (k == 1)
                    {
                        PutAura(p, kUnholyFrenzy);
                        p->CastSpell(p, kBloodlust, true);
                    }
                    else
                    {
                        for (Pet* treant : Treants(*p))
                        {
                            treant->Auras().RemoveAurasDueToSpell(kBloodlust);
                        }
                    }
                    return;
                }
                for (Pet* treant : Treants(*p))
                {
                    m_swing[k] = uint32(treant->GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                    m_rec.Note("treant: swing " + std::to_string(m_swing[k]) + ", Bloodlust " +
                               Word(treant->Auras().HasAura(kBloodlust)));
                }
                if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kUnholyFrenzy);
                    p->Auras().RemoveAurasDueToSpell(kBloodlust);
                    p->Auras().RemoveAurasDueToSpell(kSated);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "swing=" + std::to_string(m_swing[0]) + "/" + std::to_string(m_swing[1]) + "/" +
                                          std::to_string(m_swing[2]);
                bool const ok = m_swing[0] == 1724 && m_swing[1] == 1326 && m_swing[2] == 1437;
                return value + (ok ? "(OK: " : "(BUG: ") + "of a raid group's hastes only the stronger counts)";
            }

        private:
            static constexpr uint32 kUnholyFrenzy = 49016;
            static constexpr uint32 kBloodlust = 2825;
            static constexpr uint32 kSated = 57724;

            uint32 m_swing[3] = { 0, 0, 0 };
        };
    }

    namespace
    {
        /**
         * S3732 `druid-summons-avoidance`: Force of Nature, the images of Mirror Image (58833) and Shadowfiend (34433)
         * called by him by call, and the share of an area attack each takes, of the Camel's and of his own, read by call.
         *
         * `treant=<camel>/<his>,image=<camel>/<his>,fiend=<camel>/<his>`, percents. OK at 10/100 each: creatures' area
         * damage is cut to a tenth, a player's is not. BUG where no summon holds an avoidance: 100/100 each.
         */
        class DruidSummonsAvoidance : public DruidTreantScenario
        {
        public:
            DruidSummonsAvoidance() : DruidTreantScenario("druid-summons-avoidance", 3732, "druidSummonsAvoidance") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(3000, 2000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    Sturdy(*camel);
                    Summon(*p, camel->Where().X(), camel->Where().Y());
                    p->CastSpell(p, kImages, true);
                    p->CastSpell(camel, kShadowfiend, true);
                    return;
                }
                std::vector<Pet*> const treants = Treants(*p);
                m_treant = Read(*p, *camel, treants.empty() ? NULL : treants.front());
                m_image = Read(*p, *camel, p->FindGuardianWithEntry(kImage));
                m_fiend = Read(*p, *camel, p->GetPet());     // it takes the pet slot
                if (Pet* fiend = p->GetPet())
                {
                    fiend->Unsummon(PET_SAVE_AS_DELETED, p);
                }
                for (uint32 entry : { kImage, kTreant })
                {
                    while (Pet* summon = p->FindGuardianWithEntry(entry))
                    {
                        summon->Unsummon(PET_SAVE_AS_DELETED, p);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "treant=" + m_treant + ",image=" + m_image + ",fiend=" + m_fiend;
                bool const ok = value == "treant=10/100,image=10/100,fiend=10/100";
                return value + (ok ? "(OK: " : "(BUG: ") + "a tenth of a creature's area damage, a player's whole)";
            }

        private:
            /// The percent of an area attack's damage (Arcane Explosion 1449) of `caster` that `victim` takes.
            static int32 AreaTaken(Unit& victim, Unit const& caster)
            {
                SpellEntry const* blast = sSpellStore.LookupEntry(1449);
                return blast ? int32(Spells::DamageTakenMultiplier(victim, caster, *blast) * 100.0f + 0.5f) : -1;
            }

            static std::string Read(Player& p, Creature& camel, Unit* summon)
            {
                return summon ? std::to_string(AreaTaken(*summon, camel)) + "/" + std::to_string(AreaTaken(*summon, p))
                              : std::string("none");
            }

            static constexpr uint32 kImages = 58833;
            static constexpr uint32 kImage = 31216;
            static constexpr uint32 kShadowfiend = 34433;

            std::string m_treant;
            std::string m_image;
            std::string m_fiend;
        };
    }

    namespace
    {
        /**
         * S3874 `druid-treants-bar`: Force of Nature (33831, triggered) at the Camel; then the client's Passive
         * reaction sent with the guid of the bar he was sent.
         *
         * `bar=<yes|no>,passive=<n>`: whether the last SMSG_PET_SPELLS names one of the treants, and the treants on
         * Passive after the action. OK at `bar=yes,passive=3`; BUG where no bar is sent: `bar=no,passive=0`.
         */
        class DruidTreantsBar : public DruidTreantScenario
        {
        public:
            DruidTreantsBar() : DruidTreantScenario("druid-treants-bar", 3874, "druidTreantsBar") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(2500, 1500), WaitRead(1500, 1000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Sturdy(*camel);
                    Summon(*p, camel->Where().X(), camel->Where().Y());
                }
                else if (k == 0)
                {
                    uint64 const guid = LastBarGuid();
                    for (Pet* treant : Treants(*p))
                    {
                        m_bar = m_bar || (guid && treant->GetObjectGuid().GetRawValue() == guid);
                    }
                    if (m_bar)
                    {
                        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                        packet << ObjectGuid(guid);
                        packet << uint32(MAKE_UNIT_ACTION_BUTTON(REACT_PASSIVE, ACT_REACTION));
                        packet << ObjectGuid();
                        packet << float(0.0f) << float(0.0f) << float(0.0f);
                        PetHandlers::HandlePetAction(*SessionOf(*p), packet);
                        m_rec.Note("the Passive reaction sent with the bar's guid");
                    }
                }
                else if (!atRead)
                {
                    for (Pet* treant : Treants(*p))
                    {
                        CharmInfo* info = treant->GetCharmInfo();
                        m_passive += info && info->HasReactState(REACT_PASSIVE) ? 1 : 0;
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = std::string("bar=") + Word(m_bar) + ",passive=" + std::to_string(m_passive);
                bool const ok = m_bar && m_passive == 3;
                return value + (ok ? "(OK: " : "(BUG: ") + "he commands the treants from a pet bar)";
            }

        private:
            /// The guid the last SMSG_PET_SPELLS names (its first eight bytes); 0 when none came.
            uint64 LastBarGuid() const
            {
                uint64 guid = 0;
                for (Recorder::Seen const& seen : m_rec.Packets())
                {
                    if (seen.opcode == SMSG_PET_SPELLS && seen.payload.size() >= 8)
                    {
                        guid = 0;
                        for (size_t b = 0; b < 8; ++b)
                        {
                            guid |= uint64(seen.payload[b]) << (8 * b);
                        }
                    }
                }
                return guid;
            }

            bool m_bar = false;
            uint32 m_passive = 0;
        };
    }

    void RegisterDruidForceOfNatureScenarios(Runner& r)
    {
        r.Register(new DruidTreantsBar());
        r.Register(new DruidTreantsRaidHaste());
        r.Register(new DruidForceOfNature());
        r.Register(new DruidTreantsServe());
        r.Register(new DruidTreantsHasteCrit());
        r.Register(new DruidSummonsAvoidance());
    }
}
