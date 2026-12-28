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

#include "Harness/StagedCasterScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Pet.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "entities/unit/CharmInfo.h"
#include "persistence/characters/pets/PetRepository.h"
#include "spells/hooks/AuraHandle.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosAuraLife.cpp
 * @brief The scenarios of an aura's life (3470 on): what it gives while it stands and takes back at its end, how it
 * passes to another unit, is saved, refreshed and ticks.
 */

namespace Harness
{
    namespace
    {
        typedef std::map<std::string, int64> Reads;

        /// A level 85 human with no talents and a Camel ten yards ahead. One step: the whole measurement is made at its
        /// act (Measure), by call, a holder's time run by its own update, and the verdict is read from what it kept
        /// (Judge).
        class AuraLifeScenario : public StagedCasterScenario
        {
        public:
            AuraLifeScenario(char const* name, int order, char const* ownCategory, uint8 classId = CLASS_PRIEST)
                : StagedCasterScenario(name, order, ownCategory, classId) {}

        protected:
            /// The step of the holders' own update.
            static constexpr uint32 kUpdateMs = 100;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(1000) }; }
            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            virtual void Measure(Player& p, Creature& camel, St const& st, Reads& reads) = 0;

            /// The measured values as `value`, and in `ok` whether they are the wanted ones.
            virtual std::string Judge(Reads const& reads, bool& ok) const = 0;

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k == 0 && !atRead && p && camel)
                {
                    Measure(*p, *camel, st, st.seen[0].reads);
                    st.seen[0].reads["measured"] = 1;
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || Read(st.seen[0].reads, "measured") != 1)
                {
                    return "INVALID(the step did not run)";
                }
                bool ok = false;
                std::string const value = Judge(st.seen[0].reads, ok);
                return value + (ok ? "(OK)" : "(BUG)");
            }

            static int64 Read(Reads const& reads, std::string const& name)
            {
                Reads::const_iterator i = reads.find(name);
                return i == reads.end() ? -2 : i->second;
            }

            static std::string Field(Reads const& reads, char const* name)
            {
                int64 const value = Read(reads, name);
                return std::string(name) + "=" + (value == -2 ? std::string("unread") : std::to_string(value));
            }

            /// The holder's own update run for `ms`, or until its time is up.
            static void Run(SpellAuraHolder& holder, int32 ms)
            {
                for (int32 ran = 0; ran < ms && holder.GetAuraDuration() > 0; ran += kUpdateMs)
                {
                    holder.UpdateHolder(kUpdateMs);
                }
            }

            /// `spell`'s effect 0 put on `target` from `caster` with `value` for its base points.
            static void PutValued(Unit& target, uint32 spell, int32 value, Unit& caster)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, &target, &caster);
                holder->AddAura(CreateAura(info, EFFECT_INDEX_0, &value, holder, &target, &caster), EFFECT_INDEX_0);
                if (!target.Auras().AddSpellAuraHolder(holder))
                {
                    delete holder;
                }
            }

            /// The creature `index` of the stage; NULL when there is none.
            Creature* CamelAt(St const& st, size_t index) const
            {
                return index < st.targets.size() ? Get(st.targets[index]) : NULL;
            }
        };

        /**
         * S3470 `aura-percent-health-end`: the priest holds Fury of the Frostwolf (22751: maximum health +20%) and is
         * given Vampiric Blood (55233: 15% of maximum health for its time), once at full health and once at half of
         * it, and loses it again. `full` and `half` read, in whole percent of the maximum before it, the rise of the
         * maximum / the rise of the health / the fall of the health at its end / the fall of the maximum; `left` is
         * the health after it less the health before it. OK at `full=15/15/15/15,half=15/15/15/15,left=0/0`; a build
         * that adds a flat amount reckoned from the maximum reads `18/15/15/18` in each.
         */
        class PercentHealthEnd : public AuraLifeScenario
        {
        public:
            PercentHealthEnd() : AuraLifeScenario("aura-percent-health-end", 3470, "percentHealth") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                PutAura(&p, kOther);
                Pass(p, "full", p.GetMaxHealth(), reads);
                Pass(p, "half", p.GetMaxHealth() / 2, reads);
                p.Auras().RemoveAurasDueToSpell(kOther);
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = true;
                std::string value, left;
                for (std::string pass : { std::string("full"), std::string("half") })
                {
                    value += (value.empty() ? "" : ",") + pass + "=";
                    for (char const* name : { "maxUp", "healthUp", "healthDown", "maxDown" })
                    {
                        int64 const read = Read(reads, pass + name);
                        value += std::to_string(read) + (std::string(name) == "maxDown" ? "" : "/");
                        ok = ok && read == 15;
                    }
                    left += (left.empty() ? "" : "/") + std::to_string(Read(reads, pass + "left"));
                    ok = ok && Read(reads, pass + "left") == 0;
                }
                return value + ",left=" + left;
            }

        private:
            static constexpr uint32 kOther = 22751;
            static constexpr uint32 kVampiricBlood = 55233;

            static void Pass(Player& p, std::string const& pass, uint32 health, Reads& reads)
            {
                p.SetHealth(health);
                int64 const maxBefore = p.GetMaxHealth();
                int64 const before = p.GetHealth();
                PutAura(&p, kVampiricBlood);
                int64 const maxUnder = p.GetMaxHealth();
                int64 const under = p.GetHealth();
                p.Auras().RemoveAurasDueToSpell(kVampiricBlood);
                int64 const after = p.GetHealth();
                auto percent = [maxBefore](int64 amount) { return int64(std::lround(100.0 * amount / maxBefore)); };
                reads[pass + "maxUp"] = percent(maxUnder - maxBefore);
                reads[pass + "healthUp"] = percent(under - before);
                reads[pass + "healthDown"] = percent(under - after);
                reads[pass + "maxDown"] = percent(maxUnder - int64(p.GetMaxHealth()));
                reads[pass + "left"] = after - before;
            }
        };

        /**
         * S3471 `aura-steal-caster`: the first Camel holds Power Word: Fortitude (79105) it cast on itself and Arcane
         * Brilliance (79058) the second Camel cast on it; the priest steals both (RemoveAurasDueToSpellBySteal, as
         * Spellsteal does). `self` and `third` name the caster of the holder he then has. OK at
         * `self=stealer,third=third`; a build that names the unit stolen from reads `victim` in each.
         */
        class StealCaster : public AuraLifeScenario
        {
        public:
            StealCaster() : AuraLifeScenario("aura-steal-caster", 3471, "stealCaster") {}

        protected:
            uint32 TargetCount() const override { return 2; }

            void Measure(Player& p, Creature& camel, St const& st, Reads& reads) override
            {
                Creature* third = CamelAt(st, 1);
                if (!third)
                {
                    return;
                }
                reads["self"] = Steal(p, camel, camel, *third, kOwnBuff);
                reads["third"] = Steal(p, camel, *third, *third, kOtherBuff);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "self") == kStealer && Read(reads, "third") == kThird;
                return "self=" + Who(Read(reads, "self")) + ",third=" + Who(Read(reads, "third"));
            }

        private:
            static constexpr uint32 kOwnBuff = 79105;
            static constexpr uint32 kOtherBuff = 79058;
            static constexpr int64 kStealer = 1;
            static constexpr int64 kVictim = 2;
            static constexpr int64 kThird = 3;

            static int64 Steal(Player& p, Creature& victim, Unit& caster, Unit& third, uint32 spell)
            {
                PutAura(&victim, spell, &caster);
                if (!victim.Auras().GetSpellAuraHolder(spell, caster.GetObjectGuid()))
                {
                    return 0;
                }
                victim.Auras().RemoveAurasDueToSpellBySteal(spell, caster.GetObjectGuid(), &p);
                SpellAuraHolder const* stolen = p.Auras().GetSpellAuraHolder(spell);
                if (!stolen)
                {
                    return 0;
                }
                ObjectGuid const named = stolen->GetCasterGuid();
                p.Auras().RemoveAurasDueToSpell(spell);
                return named == p.GetObjectGuid() ? kStealer : named == victim.GetObjectGuid() ? kVictim
                       : named == third.GetObjectGuid() ? kThird : 0;
            }

            static std::string Who(int64 who)
            {
                return who == kStealer ? "stealer" : who == kVictim ? "victim" : who == kThird ? "third" : "none";
            }
        };

        /**
         * S3472 `aura-saved-period-phase`: the priest's pet holds its own Rejuvenation (774: 12 s, a tick every 3 s);
         * it runs 1 s, the pet's auras are saved and loaded again (Pet::_SaveAuras, Pet::_LoadAuras, no time passed),
         * and the loaded holder runs to its end, the pet's health set to 1 before each update so that every tick is
         * seen. `timer` is the time to the first tick after the load, `ticks` the ticks dealt after it. OK at
         * `remaining=11000,timer=2000,ticks=4`; a build that starts a whole period at the load reads `timer=3000`,
         * `ticks=3`.
         */
        class SavedPeriodPhase : public AuraLifeScenario
        {
        public:
            SavedPeriodPhase() : AuraLifeScenario("aura-saved-period-phase", 3472, "savedPhase") {}

        protected:
            uint32 PetEntry() const override { return kImp; }

            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                Pet* pet = p.GetPet();
                if (!pet)
                {
                    return;
                }
                PutAura(pet, kRejuvenation);
                SpellAuraHolder* holder = pet->Auras().GetSpellAuraHolder(kRejuvenation);
                if (!holder)
                {
                    return;
                }
                Run(*holder, 1000);
                uint32 const number = pet->GetCharmInfo()->GetPetNumber();
                pet->_SaveAuras(p.GetPetCache());
                pet->_LoadAuras(0, p.GetPetCache());
                PetRepository::DeleteAuras(number);
                p.GetPetCache().ErasePet(number);

                holder = pet->Auras().GetSpellAuraHolder(kRejuvenation);
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!aura)
                {
                    return;
                }
                reads["remaining"] = holder->GetAuraDuration();
                reads["timer"] = aura->GetPeriodicTimer();
                int64 ticks = 0;
                while (holder->GetAuraDuration() > 0)
                {
                    pet->SetHealth(1);
                    holder->UpdateHolder(kUpdateMs);
                    ticks += pet->GetHealth() > 1 ? 1 : 0;
                }
                reads["ticks"] = ticks;
                pet->Auras().RemoveAurasDueToSpell(kRejuvenation);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "remaining") == 11000 && Read(reads, "timer") == 2000 && Read(reads, "ticks") == 4;
                return Field(reads, "remaining") + "," + Field(reads, "timer") + "," + Field(reads, "ticks");
            }

        private:
            static constexpr uint32 kImp = 416;
            static constexpr uint32 kRejuvenation = 774;
        };

        /**
         * S3473 `aura-script-refresh-ticks`: the priest's Corruption (172: 18 s, a tick every 3 s) on the Camel runs
         * 4 s, is refreshed as a class script refreshes it (AuraHandle::ResetDuration), and runs to its end; the
         * second time it is refreshed twice in a row. `duration` is its time left after the refresh, `ticks` the
         * ticks dealt from there. OK at `duration=20000,ticks=7,twiceDuration=20000,twiceTicks=7` (the 2 s due tick
         * on top of 18 s, once); a build that only fills the duration up reads `18000` and `6`.
         */
        class ScriptRefreshTicks : public AuraLifeScenario
        {
        public:
            ScriptRefreshTicks() : AuraLifeScenario("aura-script-refresh-ticks", 3473, "scriptRefresh") {}

        protected:
            void Measure(Player& p, Creature& camel, St const& /*st*/, Reads& reads) override
            {
                Pass(p, camel, 1, "duration", "ticks", reads);
                Pass(p, camel, 2, "twiceDuration", "twiceTicks", reads);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "duration") == 20000 && Read(reads, "ticks") == 7 &&
                     Read(reads, "twiceDuration") == 20000 && Read(reads, "twiceTicks") == 7;
                return Field(reads, "duration") + "," + Field(reads, "ticks") + "," + Field(reads, "twiceDuration") +
                       "," + Field(reads, "twiceTicks");
            }

        private:
            static constexpr uint32 kCorruption = 172;

            static void Pass(Player& p, Creature& camel, uint32 times, char const* duration, char const* count, Reads& reads)
            {
                PutReadyAura(&camel, kCorruption, 18000, &p);
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kCorruption, p.GetObjectGuid());
                if (!holder)
                {
                    return;
                }
                Run(*holder, 4000);
                for (uint32 n = 0; n < times; ++n)
                {
                    AuraHandle(*holder).ResetDuration();
                }
                reads[duration] = holder->GetAuraDuration();
                int64 ticks = 0;
                while (holder->GetAuraDuration() > 0)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    holder->UpdateHolder(kUpdateMs);
                    ticks += camel.GetHealth() < camel.GetMaxHealth() ? 1 : 0;
                }
                reads[count] = ticks;
                camel.SetHealth(camel.GetMaxHealth());
                camel.Auras().RemoveAurasDueToSpell(kCorruption);
            }
        };

    }

    void RegisterAuraLifeScenarios(Runner& r)
    {
        r.Register(new PercentHealthEnd());
        r.Register(new StealCaster());
        r.Register(new SavedPeriodPhase());
        r.Register(new ScriptRefreshTicks());
    }
}
