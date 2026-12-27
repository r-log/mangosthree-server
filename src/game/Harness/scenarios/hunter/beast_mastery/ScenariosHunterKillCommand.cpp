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

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"

#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterKillCommand.cpp
 * @brief The scenarios of Kill Command (2832, 2833, 2834).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kImprovedKillCommand = 35030;

        /// What the three share: the reads of the packets of the pet's blow (83381).
        class KillCommandScenario : public BeastScenario
        {
        public:
            KillCommandScenario(char const* name, int order, char const* ownCategory)
                : BeastScenario(name, order, ownCategory) {}

        protected:
            /// The casts of 83381 sent since `from`.
            static uint32 BlowCasts(Recorder const& log, size_t from)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                uint32 casts = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string fields;
                    if (packets[i].opcode == SMSG_SPELL_GO && !packets[i].payload.empty() &&
                        Trace::DecodeSpellCast(true, &packets[i].payload[0], packets[i].payload.size(), log.Roles(),
                                               fields) &&
                        fields.find("spell=83381 ") != std::string::npos)
                    {
                        ++casts;
                    }
                }
                return casts;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 35029: 26 fields, fnv 1ed2afcf
{ 35029, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35030: 26 fields, fnv 7becc6e4
{ 35030, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }
        };

        /**
         * S2832 `hunter-kill-command`: a Beast Mastery hunter and a wolf at 10000 ranged attack power against a Camel
         * without armor. Kill Command with the wolf's blow forced to a hit, a critical and a dodge. A hit is 6008 to
         * 6156 (849 to 996, and 0.516 of his ranged attack power) times the wolf's percents, a critical twice that.
         * `hit=<in|out|none>,crit=<in|out|none>,dodge=<0|hit|none>,spent=<focus>/...`; a dodge is 0 when 83381 was
         * cast and dealt nothing, none when it was not cast.
         * BUG `hit=none,crit=none,dodge=none,spent=40/40/40`; OK `hit=in,crit=in,dodge=0,spent=40/40/40`.
         */
        class HunterKillCommand : public KillCommandScenario
        {
        public:
            HunterKillCommand() : KillCommandScenario("hunter-kill-command", 2832, "hunterKillCommand") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                HoldRangedPower(*him, 10000);
                NoArmor(camel);
                SetVictim(pet, &camel);
                float const percent = PetPercent(pet);
                float const low = std::floor(6008.0f * percent) - 3.0f;
                float const high = std::ceil(6156.0f * percent) + 3.0f;

                m_value = "hit=";
                std::string spent;
                static Blow const blows[] = { Blow::Hit, Blow::Crit, Blow::Dodge };
                for (uint32 i = 0; i < 3; ++i)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    size_t const from = m_rec.Packets().size();
                    uint32 took = 0;
                    CommandPet(*him, pet, blows[i], 100, took);
                    spent += (i ? "/" : "") + std::to_string(took);
                    if (blows[i] == Blow::Hit)
                    {
                        m_value += CommandDamage(m_rec, from, pet, low, high);
                    }
                    else if (blows[i] == Blow::Crit)
                    {
                        m_value += ",crit=" + std::string(CommandDamage(m_rec, from, pet, 2.0f * low, 2.0f * high));
                    }
                    else
                    {
                        bool const dealt = std::string(CommandDamage(m_rec, from, pet, 1.0f, 1.0e9f)) == "in";
                        m_value += std::string(",dodge=") +
                                   (BlowCasts(m_rec, from) == 0 ? "none" : dealt ? "hit" : "0");
                    }
                }
                m_value += ",spent=" + spent;
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "hit=in,crit=in,dodge=0,spent=40/40/40",
                              "Kill Command makes the pet strike its target");
            }

        private:
            std::string m_value;
        };

        /**
         * S2833 `hunter-kill-command-refused`: Kill Command from 100 focus with a wolf on nobody, then 14 yards from
         * its victim, then 20 yards from it while the victim's combat reach is a large boss's 20 (where a chasing pet
         * stops), then stunned by the Camel's Hammer of Justice, then well, then dead, then gone. Each the cast's
         * answer, and the focus all of them took.
         * `none=<answer>,dead=<answer>,idle=<answer>,far=<answer>,large=<answer>,stunned=<answer>,well=<answer>,
         * spent=<focus>`.
         * BUG `none=no-pet,dead=dead,idle=ok,far=ok,large=ok,stunned=ok,well=ok,spent=200`;
         * OK `none=no-pet,dead=dead,idle=no-target,far=out-of-range,large=ok,stunned=not-now,well=ok,spent=80`.
         */
        class HunterKillCommandRefused : public KillCommandScenario
        {
        public:
            HunterKillCommandRefused()
                : KillCommandScenario("hunter-kill-command-refused", 2833, "hunterKillCommandRefused") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                uint32 spent = 0;
                SetVictim(pet, NULL);
                std::string const idle = Command(*him, spent);

                SetVictim(pet, &camel);
                float const facing = him->Where().Facing();
                float const x = pet.Where().X();
                float const y = pet.Where().Y();
                float const z = pet.Where().Z();
                // the Camel stands 8 yards before him
                auto const behindHim = [&](float yards)
                {
                    float const backX = him->Where().X() - yards * std::cos(facing);
                    float const backY = him->Where().Y() - yards * std::sin(facing);
                    pet.NearTeleportTo(backX, backY, Ground(backX, backY, z), facing);
                };
                behindHim(6.0f);
                std::string const farOff = Command(*him, spent);

                float const reach = camel.GetFloatValue(UNIT_FIELD_COMBATREACH);
                camel.SetFloatValue(UNIT_FIELD_COMBATREACH, 20.0f);
                behindHim(12.0f);
                std::string const large = Command(*him, spent);
                camel.SetFloatValue(UNIT_FIELD_COMBATREACH, reach);
                pet.NearTeleportTo(x, y, z, facing);

                m_staged = StunPet(pet, camel);
                std::string const stunned = Command(*him, spent);
                pet.Auras().RemoveAurasDueToSpell(kHammerOfJustice);

                SetVictim(pet, &camel);
                std::string const well = Command(*him, spent);

                pet.SetHealth(0);
                pet.SetDeathState(JUST_DIED);
                std::string const dead = Command(*him, spent);
                EndPet(*him);
                std::string const none = Command(*him, spent);

                m_value = "none=" + none + ",dead=" + dead + ",idle=" + idle + ",far=" + farOff + ",large=" + large +
                          ",stunned=" + stunned + ",well=" + well + ",spent=" + std::to_string(spent);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged)
                {
                    return m_value + "(BUG: the stun was not staged)";
                }
                return Judged(m_value,
                              "none=no-pet,dead=dead,idle=no-target,far=out-of-range,large=ok,stunned=not-now,well=ok,"
                              "spent=80",
                              "a pet that cannot strike refuses Kill Command, which then costs nothing");
            }

        private:
            /// 34026 ready and cast by him from 100 focus; the cast's answer, and the focus it took added to `spent`.
            static std::string Command(Player& him, uint32& spent)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kKillCommand);
                if (!info)
                {
                    return "no-spell";
                }
                ReadyAgain(him, kKillCommand);
                uint32 const before = SetFocus(him, 100);
                std::unique_ptr<Spell> probe(new Spell(&him, info, false));
                probe->m_targets.setUnitTarget(&him);
                SpellCastResult const result = probe->CheckCast(true);
                him.CastSpell(&him, kKillCommand, false);
                uint32 const after = FocusOf(him);
                spent += before > after ? before - after : 0;
                switch (result)
                {
                    case SPELL_CAST_OK:                             return "ok";
                    case SPELL_FAILED_NO_PET:                       return "no-pet";
                    case SPELL_FAILED_TARGETS_DEAD:                 return "dead";
                    case SPELL_FAILED_BAD_IMPLICIT_TARGETS:         return "no-target";
                    case SPELL_FAILED_OUT_OF_RANGE:                 return "out-of-range";
                    case SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW:       return "not-now";
                    default:                                        return "result" + std::to_string(int32(result));
                }
            }

            bool m_staged = false;
            std::string m_value;
        };

        /**
         * S2834 `hunter-improved-kill-command`: with Improved Kill Command rank 2 (35030) and the wolf's critical chance
         * against the Camel held at 90, twenty Kill Commands that land, the Camel healed between them.
         * `blows=<hits of 83381>,crits=<of them critical>`.
         * BUG `blows=0,crits=0`; OK `blows=20,crits=20`.
         */
        class HunterImprovedKillCommand : public KillCommandScenario
        {
        public:
            HunterImprovedKillCommand()
                : KillCommandScenario("hunter-improved-kill-command", 2834, "hunterImprovedKillCommand") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kImprovedKillCommand }; }

            /// The second rank alone: it takes the place of the first, which TreeTalents would put before it.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return HunterTalents(BeastTalents()); }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                SetVictim(pet, &camel);
                size_t const from = m_rec.Packets().size();
                for (uint32 i = 0; i < 20; ++i)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    ReadyAgain(*him, kKillCommand);
                    SetFocus(*him, 100);
                    HoldPetCrit(pet, camel, 90.0f);
                    DropForced();
                    Force(pet, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    him->CastSpell(him, kKillCommand, false);
                    DropForced();
                }

                uint32 blows = 0;
                uint32 crits = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == pet.GetObjectGuid().GetRawValue() && hit.spell == kKillCommandHit)
                    {
                        ++blows;
                        crits += (hit.hitInfo & 0x2) ? 1 : 0;
                    }
                }
                m_value = "blows=" + std::to_string(blows) + ",crits=" + std::to_string(crits);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "blows=20,crits=20",
                              "Improved Kill Command raises the critical chance of the pet's blow by 10");
            }

        private:
            std::string m_value;
        };
    }

    void RegisterHunterKillCommandScenarios(Runner& r)
    {
        r.Register(new HunterKillCommand());
        r.Register(new HunterKillCommandRefused());
        r.Register(new HunterImprovedKillCommand());
    }
}
