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

#include "Harness/ForcedSeams.h"
#include "Harness/scenarios/engine/ProcStackScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/player/GenderModel.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "social/groups/Group.h"
#include "spells/auras/SpellAuras.h"
#include "Opcodes.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosAuraRules.cpp
 * @brief The scenarios of single aura rules (3850 on), on the staging of the proc and stacking ones: a level 85 human
 * priest with no talents and a Camel ten yards ahead.
 */

namespace Harness
{
    using namespace PriestScenarios;
    using namespace ProcStacking;

    namespace
    {
        /**
         * S3850 `aura-bladestorm-refuses-control`: Bladestorm (46924) put on the priest, then asked what it refuses of
         * Hammer of Justice (853, a stun), Fear (5782), Polymorph (118) and Disarm (676). Its text reads "cannot be
         * stopped unless killed or disarmed". OK at `held=1,stun=1,fear=1,polymorph=1,disarm=0`.
         */
        class BladestormRefusals : public ProcStackScenario
        {
        public:
            BladestormRefusals() : ProcStackScenario("aura-bladestorm-refuses-control", 3850, "bladestormRefusals") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                PutReadyAura(&p, 46924, kAuraMs);
                reads["held"] = Held(p, 46924);
                reads["stun"] = Refuses(p, 853);
                reads["fear"] = Refuses(p, 5782);
                reads["polymorph"] = Refuses(p, 118);
                reads["disarm"] = Refuses(p, 676);
                p.Auras().RemoveAurasDueToSpell(46924);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "held") == 1 && Read(reads, "stun") == 1 && Read(reads, "fear") == 1 &&
                     Read(reads, "polymorph") == 1 && Read(reads, "disarm") == 0;
                return Fields(reads, { "held", "stun", "fear", "polymorph", "disarm" });
            }

        private:
            static int64 Refuses(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info && p.IsImmuneToSpell(info, false) ? 1 : 0;
            }
        };

        /**
         * S3851 `aura-retribution-overflow-two-paladins`: the priest in one group with two paladins beside him. The
         * first, without Communion, casts Retribution Aura Overflow (63531) at itself; a second later the other, who
         * holds Communion (31876), does. The priest is read after the area has pulsed. OK at `holders=2,percent=3`
         * (with one holder for both paladins the priest keeps the first's 0 percent).
         */
        class RetributionOverflows : public ProcStackScenario
        {
        public:
            RetributionOverflows() : ProcStackScenario("aura-retribution-overflow-two-paladins", 3851, "retributionOverflows") {}

        protected:
            std::vector<uint32> Waits() const override { return { 1500, 1500, 1500 }; }

            void Act(uint32 k, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                if (k == 0)
                {
                    m_group.reset(new Group());
                    p.SetGroup(m_group.get(), 0);
                    m_plain = Paladin(p, 2.0f);
                    m_communion = Paladin(p, -2.0f);
                    if (Player* plain = sPlayerRegistry.Find(m_plain))
                    {
                        plain->CastSpell(plain, kOverflow, true);
                    }
                }
                else if (k == 1)
                {
                    if (Player* communion = sPlayerRegistry.Find(m_communion))
                    {
                        PutReadyAura(communion, kCommunion, kAuraMs);
                        communion->CastSpell(communion, kOverflow, true);
                    }
                }
                else
                {
                    reads["holders"] = 0;
                    reads["percent"] = 0;
                    UnitAuras::SpellAuraHolderBounds const bounds = p.Auras().GetSpellAuraHolderBounds(kOverflow);
                    for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                    {
                        ++reads["holders"];
                        if (Aura* aura = i->second->GetAuraByEffectIndex(EFFECT_INDEX_1))
                        {
                            reads["percent"] = std::max<int64>(reads["percent"], aura->GetModifier()->m_amount);
                        }
                    }
                    for (ObjectGuid guid : { m_plain, m_communion })
                    {
                        if (Player* paladin = sPlayerRegistry.Find(guid))
                        {
                            paladin->Auras().RemoveAurasDueToSpell(kOverflow);
                            paladin->Auras().RemoveAurasDueToSpell(kCommunion);
                            paladin->SetGroup(NULL);
                        }
                    }
                    p.Auras().RemoveAurasDueToSpell(kOverflow);
                    p.SetGroup(NULL);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "holders") == 2 && Read(reads, "percent") == 3;
                return Fields(reads, { "holders", "percent" });
            }

        private:
            /// A level 85 paladin `aside` yards from the priest, in his group.
            ObjectGuid Paladin(Player& p, float aside)
            {
                float const x = p.Where().X();
                float const y = p.Where().Y() + aside;
                Player* paladin = SpawnPlayer(x, y, Ground(x, y, p.Where().Z()), PlayerFacing(), CLASS_PALADIN);
                if (!paladin)
                {
                    return ObjectGuid();
                }
                paladin->SetLevel(85);
                paladin->InitStatsForLevel(true);
                paladin->SetGroup(m_group.get(), 0);
                return paladin->GetObjectGuid();
            }

            static constexpr uint32 kOverflow = 63531;
            static constexpr uint32 kCommunion = 31876;                 ///< adds 3 to the overflow's second effect

            std::unique_ptr<Group> m_group;
            ObjectGuid m_plain, m_communion;
        };

        /**
         * S3852 `aura-icon-pairs-stay-apart`: the priest and the Camel stand in for two casters on the Camel. His
         * Pyroblast (11366) then his Pyroblast! (92315), then the Camel's Pyroblast; then his Charge Stun (7922) and the
         * Camel's Typhoon (61391). OK at `own=1,other=2,charge=1,typhoon=1`: his own Pyroblast! takes his Pyroblast
         * off, another caster's stands beside it, and two stuns of one icon both stand.
         */
        class IconPairsOfTwoCasters : public ProcStackScenario
        {
        public:
            IconPairsOfTwoCasters() : ProcStackScenario("aura-icon-pairs-stay-apart", 3852, "iconPairsStayApart") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&camel, 11366, kAuraMs, &p);
                PutReadyAura(&camel, 92315, kAuraMs, &p);
                reads["own"] = Held(camel, 11366) + Held(camel, 92315);
                PutReadyAura(&camel, 11366, kAuraMs, &camel);
                reads["other"] = Held(camel, 11366) + Held(camel, 92315);
                PutReadyAura(&camel, 7922, kAuraMs, &p);
                PutReadyAura(&camel, 61391, kAuraMs, &camel);
                reads["charge"] = Held(camel, 7922);
                reads["typhoon"] = Held(camel, 61391);
                for (uint32 spell : { 11366u, 92315u, 7922u, 61391u })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "own") == 1 && Read(reads, "other") == 2 && Read(reads, "charge") == 1 &&
                     Read(reads, "typhoon") == 1;
                return Fields(reads, { "own", "other", "charge", "typhoon" });
            }
        };

        /**
         * S3853 `aura-heal-of-a-hit-lands-after-it`: the priest holds Earth Shield (974) of his own and the Camel's
         * swing at him is forced to hit; each step is one such swing, four seconds apart (the heal 379 has a three
         * second proc cooldown).
         *  0. at full health: the heal comes once the swing is off his health, so not all of it is overheal (`healed`,
         *     `landed`);
         *  1. with two extra attacks on the Camel: the heal comes before the second swing is made (`early`);
         *  2. the shield at its last charge: it heals and is gone (`last`, `gone`);
         *  3. at 1 health: he dies and no heal comes (`dead`, `lethal`), and he is raised again.
         * OK at `healed=1,landed=1,early=1,last=1,gone=1,dead=1,lethal=0`.
         */
        class HealAfterTheHit : public ProcStackScenario
        {
        public:
            HealAfterTheHit() : ProcStackScenario("aura-heal-of-a-hit-lands-after-it", 3853, "healAfterTheHit") {}

        protected:
            /// Away from the Camel, so that he neither parries nor blocks its swing.
            float PlayerFacing() const override { return M_PI_F; }
            /// The last step's swing kills him.
            bool Dies() const override { return true; }

            std::vector<uint32> Waits() const override { return { 4000, 4000, 4000, 4000 }; }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                p.Auras().RemoveAurasDueToSpell(974);
                PutReadyAura(&p, 974, kAuraMs);
                p.SetHealth(k == 3 ? 1 : p.GetMaxHealth());
                if (k == 2)
                {
                    if (SpellAuraHolder* shield = p.Auras().GetSpellAuraHolder(974))
                    {
                        shield->SetAuraCharges(1);
                    }
                }
                ForcedOutcomes::Install();
                StagedMeleeServices::Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel.Combat().m_extraAttacks = k == 1 ? 2 : 0;
                size_t const from = m_rec.Packets().size();
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
                camel.Combat().m_extraAttacks = 0;
                StagedMeleeServices::EndForced();

                // a heal log: the target's and the caster's packed guids, the spell
                int64 const heals = CountNaming(from, SMSG_SPELLHEALLOG, 2, 0, 379);
                if (k == 0)
                {
                    reads["healed"] = heals;
                    reads["landed"] = HealLanded(from) ? 1 : 0;
                }
                else if (k == 1)
                {
                    reads["early"] = heals == 1 && SwingsBeforeTheHeal(from) == 1 ? 1 : 0;
                }
                else if (k == 2)
                {
                    reads["last"] = heals;
                    reads["gone"] = Held(p, 974) ? 0 : 1;
                }
                else
                {
                    reads["dead"] = p.IsAlive() ? 0 : 1;
                    reads["lethal"] = heals;
                    if (!p.IsAlive())
                    {
                        p.ResurrectPlayer(1.0f);
                        p.SpawnCorpseBones();
                    }
                }
                p.Auras().RemoveAurasDueToSpell(974);
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "healed") == 1 && Read(reads, "landed") == 1 && Read(reads, "early") == 1 &&
                     Read(reads, "last") == 1 && Read(reads, "gone") == 1 && Read(reads, "dead") == 1 &&
                     Read(reads, "lethal") == 0;
                return Fields(reads, { "healed", "landed", "early", "last", "gone", "dead", "lethal" });
            }

        private:
            /// Whether a heal of 379 recorded from index `from` restored health: cast before the swing is off a full
            /// health it would be all overheal.
            bool HealLanded(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == 379)
                    {
                        return log.overheal < log.heal;
                    }
                }
                return false;
            }

            /// The swings' packets recorded from index `from` before the first heal of 379; -1 when none healed.
            int64 SwingsBeforeTheHeal(size_t from) const
            {
                int64 swings = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode == SMSG_ATTACKERSTATEUPDATE)
                    {
                        ++swings;
                    }
                    else if (packets[i].opcode == SMSG_SPELLHEALLOG && NamesSpell(packets[i].payload, 2, 0, 379))
                    {
                        return swings;
                    }
                }
                return -1;
            }
        };

        /**
         * S3854 `aura-scaled-buff-lower-level`: the amount the priest's Battle Shout (6673) would have on the Camel,
         * the priest at level 83 and the Camel at 84 (above him) and then at 76 (below him). A buff scaled by level
         * takes the lower of the two: 465 (level 83; the Camel's own level would give 505) and 133 (level 76).
         */
        class BuffAtTheLowerLevel : public ProcStackScenario
        {
        public:
            BuffAtTheLowerLevel() : ProcStackScenario("aura-scaled-buff-lower-level", 3854, "scaledBuffLevel") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                SpellEntry const* shout = sSpellStore.LookupEntry(6673);
                if (!shout)
                {
                    return;
                }
                uint32 const own = p.getLevel();
                uint32 const camels = camel.getLevel();
                p.SetLevel(83);
                camel.SetLevel(84);
                reads["higher"] = p.Combat().CalculateSpellDamage(&camel, shout, EFFECT_INDEX_0);
                camel.SetLevel(76);
                reads["lower"] = p.Combat().CalculateSpellDamage(&camel, shout, EFFECT_INDEX_0);
                camel.SetLevel(camels);
                p.SetLevel(own);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "higher") == 465 && Read(reads, "lower") == 133;
                return Fields(reads, { "higher", "lower" });
            }
        };

        /**
         * S3855 `aura-frenzy-and-bloodlust`: Unholy Frenzy (49016, 20%) and Bloodlust (2825, 30%) on the priest, both
         * stay and only the stronger haste counts. His main hand's swing time and the haste speed his runes and energy
         * would follow, each in thousandths of the bare one, with: Frenzy alone; Bloodlust on it; Bloodlust gone; then
         * Bloodlust first and Frenzy on it; both gone. OK at
         * `weak=833,both=769,left=833,other=769,held=2,speedBoth=1300,speedLeft=1200,end=1000`.
         */
        class FrenzyAndBloodlust : public ProcStackScenario
        {
        public:
            FrenzyAndBloodlust() : ProcStackScenario("aura-frenzy-and-bloodlust", 3855, "frenzyAndBloodlust") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                double const swing = p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                double const speed = p.MeleeHasteSpeed();
                auto swingNow = [&]() { return int64(std::llround(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME) * 1000.0 / swing)); };
                auto speedNow = [&]() { return int64(std::llround(p.MeleeHasteSpeed() * 1000.0 / speed)); };

                PutDivided(p, 49016, p, 1);
                reads["weak"] = swingNow();
                PutDivided(p, 2825, p, 1);
                reads["both"] = swingNow();
                reads["speedBoth"] = speedNow();
                p.Auras().RemoveAurasDueToSpell(2825);
                reads["left"] = swingNow();
                reads["speedLeft"] = speedNow();
                p.Auras().RemoveAurasDueToSpell(49016);

                PutDivided(p, 2825, p, 1);
                PutDivided(p, 49016, p, 1);
                reads["other"] = swingNow();
                reads["held"] = Held(p, 2825) + Held(p, 49016);
                p.Auras().RemoveAurasDueToSpell(49016);
                p.Auras().RemoveAurasDueToSpell(2825);
                reads["end"] = swingNow();
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                auto within = [&](char const* name, int64 wanted)
                {
                    return Read(reads, name) >= wanted - 1 && Read(reads, name) <= wanted + 1;
                };
                ok = within("weak", 833) && within("both", 769) && within("left", 833) && within("other", 769) &&
                     Read(reads, "held") == 2 && within("speedBoth", 1300) && within("speedLeft", 1200) && within("end", 1000);
                return Fields(reads, { "weak", "both", "left", "other", "held", "speedBoth", "speedLeft", "end" });
            }
        };

        /**
         * S3856 `aura-gender-change-keeps-model`: the priest, turned into a sheep by Polymorph (118), has his gender
         * changed as `.modify gender` changes it (PlayerModel::RefreshForGender). `kept` is 1 when he still shows the
         * sheep, `native` when the sheep gone shows the new gender's model. OK at `sheep=1,kept=1,native=1`.
         */
        class GenderChangeInAForm : public ProcStackScenario
        {
        public:
            GenderChangeInAForm() : ProcStackScenario("aura-gender-change-keeps-model", 3856, "genderChange") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                uint8 const gender = p.getGender();
                uint32 const own = p.GetNativeDisplayId();
                PutReadyAura(&p, 118, kAuraMs);
                uint32 const sheep = p.GetDisplayId();
                reads["sheep"] = sheep != own ? 1 : 0;

                p.SetByteValue(UNIT_FIELD_BYTES_0, 2, gender == GENDER_MALE ? GENDER_FEMALE : GENDER_MALE);
                PlayerModel::RefreshForGender(p);
                reads["kept"] = p.GetDisplayId() == sheep ? 1 : 0;
                p.Auras().RemoveAurasDueToSpell(118);
                reads["native"] = p.GetDisplayId() == p.GetNativeDisplayId() && p.GetDisplayId() != own ? 1 : 0;

                p.SetByteValue(UNIT_FIELD_BYTES_0, 2, gender);
                PlayerModel::RefreshForGender(p);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "sheep") == 1 && Read(reads, "kept") == 1 && Read(reads, "native") == 1;
                return Fields(reads, { "sheep", "kept", "native" });
            }
        };

        /**
         * S3857 `aura-front-area-has-its-own-centre`: Ground Shock (81530) cast by the priest: its area of 2 yards
         * (`$A1`) stands round a point 5 yards in front of him. The Camel is set a yard and a half plus its own size
         * beyond that point, inside, then three yards plus its size beyond it, outside. OK at `inside=1,outside=0`: a
         * point at 2 yards misses the first, and an area of 5 yards hits the second.
         */
        class FrontAreaCentre : public ProcStackScenario
        {
        public:
            FrontAreaCentre() : ProcStackScenario("aura-front-area-has-its-own-centre", 3857, "frontAreaCentre") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                float const facing = p.Where().Facing();
                Geometry::Vector3 const centre = PointNear(p, 5.0f + p.Where().Extent(), facing);
                float const from = std::hypot(centre.x - p.Where().X(), centre.y - p.Where().Y());
                reads["inside"] = Hits(p, camel, from + camel.Where().Extent() + 1.5f, facing);
                reads["outside"] = Hits(p, camel, from + camel.Where().Extent() + 3.0f, facing);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "inside") == 1 && Read(reads, "outside") == 0;
                return Fields(reads, { "inside", "outside" });
            }

        private:
            /// Whether Ground Shock damages the Camel set `yards` in front of the priest.
            int64 Hits(Player& p, Creature& camel, float yards, float facing)
            {
                float const x = p.Where().X() + yards * std::cos(facing);
                float const y = p.Where().Y() + yards * std::sin(facing);
                camel.GetMap()->CreatureRelocation(&camel, x, y, Ground(x, y, P0.z), camel.Where().Facing());
                camel.SetHealth(camel.GetMaxHealth());
                ForcedOutcomes::Install();
                StagedMeleeServices::Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&p, 81530, true);
                StagedMeleeServices::EndForced();
                return camel.GetHealth() < camel.GetMaxHealth() ? 1 : 0;
            }
        };


        /**
         * S3858 `aura-guardian-haste-with-the-raids`: the priest's Force of Nature treants follow his haste. With
         * Unholy Frenzy (49016, 20%) on him and Bloodlust (2825, 30%) cast, which reaches them too, a treant's swing is
         * sped by its own Bloodlust alone (`with`); its Bloodlust taken off, by his Frenzy (`without`). Each in
         * thousandths of its swing before either. OK at `treants=1,with=769,without=833`.
         */
        class GuardianRaidHaste : public ProcStackScenario
        {
        public:
            GuardianRaidHaste() : ProcStackScenario("aura-guardian-haste-with-the-raids", 3858, "guardianRaidHaste") {}

        protected:
            std::vector<uint32> Waits() const override { return { 1500, 1500, 1500, 1500 }; }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                if (k == 0)
                {
                    float const x = camel.Where().X();
                    float const y = camel.Where().Y();
                    p.CastSpell(x, y, Ground(x, y, P0.z), 33831, true);
                    return;
                }
                std::vector<Pet*> const treants = Treants(p);
                if (treants.empty())
                {
                    reads["treants"] = 0;
                    return;
                }
                double const swing = treants.front()->GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                if (k == 1)
                {
                    reads["treants"] = 1;
                    m_plain = swing;
                    PutDivided(p, 49016, p, 1);
                    p.CastSpell(&p, 2825, true);
                    return;
                }
                int64 const sped = m_plain > 0.0 ? int64(std::llround(swing * 1000.0 / m_plain)) : -1;
                if (k == 2)
                {
                    reads["with"] = sped;
                    for (Pet* treant : treants)
                    {
                        treant->Auras().RemoveAurasDueToSpell(2825);
                    }
                    return;
                }
                reads["without"] = sped;
                p.Auras().RemoveAurasDueToSpell(2825);
                p.Auras().RemoveAurasDueToSpell(49016);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                auto within = [&](char const* name, int64 wanted)
                {
                    return Read(reads, name) >= wanted - 1 && Read(reads, name) <= wanted + 1;
                };
                ok = Read(reads, "treants") == 1 && within("with", 769) && within("without", 833);
                return Fields(reads, { "treants", "with", "without" });
            }

        private:
            /// His living treants (entry 1964).
            static std::vector<Pet*> Treants(Player& p)
            {
                std::vector<Pet*> found;
                p.CallForAllControlledUnits([&found](Unit* unit)
                {
                    Pet* pet = unit->GetEntry() == 1964 && unit->IsAlive()
                                   ? unit->GetMap()->GetPet(unit->GetObjectGuid()) : NULL;
                    if (pet)
                    {
                        found.push_back(pet);
                    }
                }, CONTROLLED_GUARDIANS);
                return found;
            }

            double m_plain = 0.0;
        };
    }

    void RegisterAuraRulesScenarios(Runner& r)
    {
        r.Register(new BladestormRefusals());
        r.Register(new RetributionOverflows());
        r.Register(new IconPairsOfTwoCasters());
        r.Register(new HealAfterTheHit());
        r.Register(new BuffAtTheLowerLevel());
        r.Register(new FrenzyAndBloodlust());
        r.Register(new GenderChangeInAForm());
        r.Register(new FrontAreaCentre());
        r.Register(new GuardianRaidHaste());
    }
}
