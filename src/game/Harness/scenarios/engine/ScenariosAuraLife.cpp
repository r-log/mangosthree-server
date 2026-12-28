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
#include "spells/pipeline/Spell.h"
#include "entities/creature/Pet.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "entities/unit/CharmInfo.h"
#include "persistence/characters/pets/PetRepository.h"
#include "spells/hooks/AuraHandle.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitCombat.h"
#include "spells/SpellModMgr.h"
#include "combat/ThreatManager.h"
#include "data/world/ObjectMgr.h"
#include "data/stores/PetLevelInfoStore.h"
#include "data/records/CreatureRecords.h"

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

        /**
         * S3474 `aura-state-lost-own-only`: Counterattack (19306: a root that asks for caster aura state 7) stands on
         * the first Camel as its own cast and on the second as the priest's; each Camel gains the state and loses it.
         * OK at `own=gone,other=held`; a build that takes every such aura off reads `other=gone`.
         */
        class StateLostOwnOnly : public AuraLifeScenario
        {
        public:
            StateLostOwnOnly() : AuraLifeScenario("aura-state-lost-own-only", 3474, "stateLost") {}

        protected:
            uint32 TargetCount() const override { return 2; }

            void Measure(Player& p, Creature& camel, St const& st, Reads& reads) override
            {
                Creature* second = CamelAt(st, 1);
                SpellEntry const* info = sSpellStore.LookupEntry(kCounterattack);
                if (!second || !info || !info->GetCasterAuraState())
                {
                    return;
                }
                reads["own"] = Lose(camel, camel, AuraState(info->GetCasterAuraState()));
                reads["other"] = Lose(*second, p, AuraState(info->GetCasterAuraState()));
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "own") == 0 && Read(reads, "other") == 1;
                return "own=" + Held(Read(reads, "own")) + ",other=" + Held(Read(reads, "other"));
            }

        private:
            static constexpr uint32 kCounterattack = 19306;

            /// 1 when `holderOf` still has the aura after the state went, 0 when not, -1 when it never had it.
            static int64 Lose(Creature& holderOf, Unit& caster, AuraState state)
            {
                holderOf.Auras().ModifyAuraState(state, true);
                PutAura(&holderOf, kCounterattack, &caster);
                if (!holderOf.Auras().HasAura(kCounterattack))
                {
                    return -1;
                }
                holderOf.Auras().ModifyAuraState(state, false);
                int64 const held = holderOf.Auras().HasAura(kCounterattack) ? 1 : 0;
                holderOf.Auras().RemoveAurasDueToSpell(kCounterattack);
                return held;
            }

            static std::string Held(int64 held)
            {
                return held == 1 ? "held" : held == 0 ? "gone" : "unread";
            }
        };

        /**
         * S3475 `aura-slow-all-attack-time`: Thunderclap 85248 on the first Camel and Sands of Time 105215 on the
         * second; `clap` and `sands` are the attack time under each in percent of the time before it. OK at
         * `clap=150,sands=130`; a build that reads the positive amount as haste reads `66` and `76`.
         */
        class SlowAllAttackTime : public AuraLifeScenario
        {
        public:
            SlowAllAttackTime() : AuraLifeScenario("aura-slow-all-attack-time", 3475, "slowAll") {}

        protected:
            uint32 TargetCount() const override { return 2; }

            void Measure(Player& /*p*/, Creature& camel, St const& st, Reads& reads) override
            {
                if (Creature* second = CamelAt(st, 1))
                {
                    reads["clap"] = Under(camel, 85248);
                    reads["sands"] = Under(*second, 105215);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "clap") == 150 && Read(reads, "sands") == 130;
                return Field(reads, "clap") + "," + Field(reads, "sands");
            }

        private:
            static int64 Under(Creature& camel, uint32 spell)
            {
                float const before = camel.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                PutAura(&camel, spell);
                float const under = camel.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                camel.Auras().RemoveAurasDueToSpell(spell);
                return before > 0.0f ? int64(100.0f * under / before + 0.001f) : -1;
            }
        };

        /**
         * S3476 `aura-glyph-fear-root`: five Camels. The fifth, which has no glyph, puts Fear (5782) on the first and
         * Psychic Scream (8122) on the second; the priest takes Glyph of Fear (56244) and Glyph of Psychic Scream
         * (55676) and puts the two on the third and fourth (Fear stands on one target of a caster at a time, hence
         * the two casters). Five seconds later each Camel's way from its place is read. OK at
         * `fear=flees,scream=flees,glyphedFear=stays,glyphedScream=stays`; a build whose fear's own root holds
         * nothing reads `flees` in all four.
         */
        class GlyphFearRoot : public AuraLifeScenario
        {
        public:
            GlyphFearRoot() : AuraLifeScenario("aura-glyph-fear-root", 3476, "glyphRoot") {}

        protected:
            uint32 TargetCount() const override { return 5; }
            std::vector<Step> Steps() const override { return { WaitRead(6000, 5000) }; }

            void Measure(Player& p, Creature& /*camel*/, St const& st, Reads& /*reads*/) override
            {
                m_places.clear();
                Creature* plain = CamelAt(st, 4);
                if (!plain)
                {
                    return;
                }
                for (size_t i = 0; i < 4; ++i)
                {
                    Creature* camel = CamelAt(st, i);
                    if (!camel)
                    {
                        return;
                    }
                    if (i == 2)
                    {
                        PutAura(&p, kGlyphOfFear);
                        PutAura(&p, kGlyphOfScream);
                    }
                    m_places.push_back(std::make_pair(camel->Where().X(), camel->Where().Y()));
                    PutAura(camel, i % 2 ? kScream : kFear, i < 2 ? static_cast<Unit*>(plain) : &p);
                }
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                AuraLifeScenario::ReadOwn(st, k, atRead, p, camel);
                if (k != 0 || !atRead || !p || m_places.size() != 4)
                {
                    return;
                }
                for (size_t i = 0; i < 4; ++i)
                {
                    if (Creature* feared = CamelAt(st, i))
                    {
                        float const dx = feared->Where().X() - m_places[i].first;
                        float const dy = feared->Where().Y() - m_places[i].second;
                        uint32 const spell = i % 2 ? kScream : kFear;
                        st.seen[0].reads["held" + std::to_string(i)] = feared->Auras().HasAura(spell) ? 1 : 0;
                        st.seen[0].reads["yards" + std::to_string(i)] = int64(std::sqrt(dx * dx + dy * dy));
                        feared->Auras().RemoveAurasDueToSpell(spell);
                    }
                }
                p->Auras().RemoveAurasDueToSpell(kGlyphOfFear);
                p->Auras().RemoveAurasDueToSpell(kGlyphOfScream);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                char const* const names[] = { "fear", "scream", "glyphedFear", "glyphedScream" };
                ok = true;
                std::string value, yards;
                for (size_t i = 0; i < 4; ++i)
                {
                    int64 const held = Read(reads, "held" + std::to_string(i));
                    int64 const way = Read(reads, "yards" + std::to_string(i));
                    std::string const word = held != 1 ? "unread" : way >= 2 ? "flees" : "stays";
                    ok = ok && word == (i < 2 ? "flees" : "stays");
                    value += (i ? "," : "") + std::string(names[i]) + "=" + word;
                    yards += (i ? "/" : "") + std::to_string(way);
                }
                return value + ",yards=" + yards;
            }

        private:
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kScream = 8122;
            static constexpr uint32 kGlyphOfFear = 56244;
            static constexpr uint32 kGlyphOfScream = 55676;
            std::vector<std::pair<float, float> > m_places;
        };

        /**
         * S3477 `aura-naaru-share-of-health`: the priest holds Gift of the Naaru (28880: "20% of total health over
         * 15 sec"), no chance to crit, his health set to 1 before each update so that every tick is read whole.
         * `share` is the sum of the ticks in whole percent of his maximum health. OK at `ticks=5,share=20`; a build
         * that heals by his attack or spell power reads a small share.
         */
        class NaaruShare : public AuraLifeScenario
        {
        public:
            NaaruShare() : AuraLifeScenario("aura-naaru-share-of-health", 3477, "naaru") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                uint16 const sheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_HOLY);
                float const crit = p.GetFloatValue(sheet);
                p.SetFloatValue(sheet, -100.0f);
                PutAura(&p, kNaaru);
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kNaaru);
                if (holder)
                {
                    int64 ticks = 0, healed = 0;
                    while (holder->GetAuraDuration() > 0)
                    {
                        p.SetHealth(1);
                        holder->UpdateHolder(kUpdateMs);
                        ticks += p.GetHealth() > 1 ? 1 : 0;
                        healed += p.GetHealth() - 1;
                    }
                    reads["ticks"] = ticks;
                    reads["share"] = int64(std::lround(100.0 * healed / p.GetMaxHealth()));
                    reads["healed"] = healed;
                }
                p.Auras().RemoveAurasDueToSpell(kNaaru);
                p.SetFloatValue(sheet, crit);
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "ticks") == 5 && Read(reads, "share") == 20;
                return Field(reads, "ticks") + "," + Field(reads, "share") + "," + Field(reads, "healed");
            }

        private:
            static constexpr uint32 kNaaru = 28880;
        };

        /**
         * S3478 `aura-classless-dot-done-percent`: the second Camel puts the creatures' Immolate (11962, a damage
         * over time without class options) worth 1000 a tick on the first, once plainly and once while it holds
         * Avenging Wrath (31884: damage done +20%). `percent` is the second tick amount in percent of the first. OK
         * at `percent=120`; a build that stops before the done-side step for such a spell reads 100.
         */
        class ClasslessDotDonePercent : public AuraLifeScenario
        {
        public:
            ClasslessDotDonePercent() : AuraLifeScenario("aura-classless-dot-done-percent", 3478, "classlessDot") {}

        protected:
            uint32 TargetCount() const override { return 2; }

            void Measure(Player& /*p*/, Creature& camel, St const& st, Reads& reads) override
            {
                Creature* caster = CamelAt(st, 1);
                if (!caster)
                {
                    return;
                }
                reads["plain"] = Tick(camel, *caster);
                PutAura(caster, kWrath);
                reads["raised"] = Tick(camel, *caster);
                caster->Auras().RemoveAurasDueToSpell(kWrath);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                int64 const plain = Read(reads, "plain");
                int64 const percent = plain > 0 ? (Read(reads, "raised") * 100 + plain / 2) / plain : -1;
                ok = percent == 120;
                return "percent=" + std::to_string(percent) + "," + Field(reads, "plain") + "," + Field(reads, "raised");
            }

        private:
            static constexpr uint32 kImmolate = 11962;
            static constexpr uint32 kWrath = 31884;

            static int64 Tick(Creature& target, Creature& caster)
            {
                PutValued(target, kImmolate, 1000, caster);
                Aura const* aura = target.Auras().GetAura(kImmolate, EFFECT_INDEX_0);
                int64 const amount = aura ? int64(aura->GetModifier()->m_amount) : -1;
                target.Auras().RemoveAurasDueToSpell(kImmolate);
                return amount;
            }
        };

        /**
         * S3479 `aura-spell-mod-flat-before-percent`: a flat modifier of +10 and a percent modifier of +50 on the
         * damage operation, for Censure's (31803) family and class mask, listed for the priest by call, and a value
         * of 100 taken through them. OK at `value=165` ((100 + 10) x 1.5); a build that adds the flat part after the
         * percent reads 160.
         */
        class FlatBeforePercent : public AuraLifeScenario
        {
        public:
            FlatBeforePercent() : AuraLifeScenario("aura-spell-mod-flat-before-percent", 3479, "modOrder") {}

        protected:
            void Measure(Player& p, Creature& camel, St const& /*st*/, Reads& reads) override
            {
                SpellEntry const* censure = sSpellStore.LookupEntry(31803);
                SpellClassOptionsEntry const* options = censure ? censure->GetSpellClassOptions() : NULL;
                SpellModMgr* mods = p.GetSpellMods();
                if (!options || !mods)
                {
                    return;
                }
                float const flat = 10.0f, percent = 50.0f;
                ClassFamilyMask const mask = options->SpellClassMask;
                // the list knows an entry by its aura: two stand-ins
                SpellModEntry const added = { reinterpret_cast<Aura const*>(&p), true, &flat, int32(SPELLMOD_DAMAGE),
                                              uint32(options->SpellClassSet), &mask, false, 0, 0 };
                SpellModEntry const raised = { reinterpret_cast<Aura const*>(&camel), false, &percent,
                                               int32(SPELLMOD_DAMAGE), uint32(options->SpellClassSet), &mask, false, 0, 0 };
                SpellModChangedSink const silent = [](SpellModChangedFact const&) {};
                mods->Change(added, true, silent);
                mods->Change(raised, true, silent);
                int32 value = 100;
                mods->ApplySpellMod(censure->ID, SPELLMOD_DAMAGE, value);
                mods->Change(added, false, silent);
                mods->Change(raised, false, silent);
                reads["value"] = value;
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "value") == 165;
                return Field(reads, "value");
            }
        };

        /**
         * S3480 `aura-percent-stat-toggle`: the priest's strength set to 100 by call with a standing +2% on it (102),
         * then a second +2% put on and taken off twenty times, as percent stat auras do (Unit::HandleStatModifier).
         * OK at `before=102,after=102`; a build that divides the product back and keeps the last bit it loses reads
         * `after=101`.
         */
        class PercentStatToggle : public AuraLifeScenario
        {
        public:
            PercentStatToggle() : AuraLifeScenario("aura-percent-stat-toggle", 3480, "statToggle") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                float const base = 100.0f - p.GetStat(STAT_STRENGTH);
                p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, BASE_VALUE, base, true);
                p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_PCT, 2.0f, true);
                reads["before"] = int64(p.GetStat(STAT_STRENGTH));
                for (uint32 n = 0; n < 20; ++n)
                {
                    p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_PCT, 2.0f, true);
                    p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_PCT, 2.0f, false);
                }
                reads["after"] = int64(p.GetStat(STAT_STRENGTH));
                p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_PCT, 2.0f, false);
                p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, BASE_VALUE, base, false);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "before") == 102 && Read(reads, "after") == 102;
                return Field(reads, "before") + "," + Field(reads, "after");
            }
        };

        /**
         * S3481 `aura-form-left-bare-hands`: a druid with nothing in his hands takes Cat Form (768) and leaves it. OK
         * at `cat=1000,after=2000`; a build that sets the swing time only for a weapon reads `after=1000`.
         */
        class FormLeftBareHands : public AuraLifeScenario
        {
        public:
            FormLeftBareHands() : AuraLifeScenario("aura-form-left-bare-hands", 3481, "bareHands", CLASS_DRUID) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    { 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
                PutAura(&p, kCat);
                reads["cat"] = int64(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                p.Auras().RemoveAurasDueToSpell(kCat);
                reads["after"] = int64(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "cat") == 1000 && Read(reads, "after") == 2000;
                return Field(reads, "cat") + "," + Field(reads, "after");
            }

        private:
            static constexpr uint32 kCat = 768;
        };

        /**
         * S3482 `aura-transform-end-in-form`: a druid in Cat Form (768) is given the Noggenfogger skeleton (16591, a
         * transform) and loses it again. `under` says the model changed, `after` which model is left. OK at
         * `under=other,after=form`; a build that puts back the native model reads `after=native`.
         */
        class TransformEndInForm : public AuraLifeScenario
        {
        public:
            TransformEndInForm() : AuraLifeScenario("aura-transform-end-in-form", 3482, "transformForm", CLASS_DRUID) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    { 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                PutAura(&p, kCat);
                uint32 const form = p.GetDisplayId();
                PutAura(&p, kSkeleton);
                uint32 const under = p.GetDisplayId();
                p.Auras().RemoveAurasDueToSpell(kSkeleton);
                uint32 const after = p.GetDisplayId();
                reads["formShown"] = form != p.GetNativeDisplayId();
                reads["changed"] = under != form;
                reads["after"] = after == form ? 1 : after == p.GetNativeDisplayId() ? 2 : 3;
                p.Auras().RemoveAurasDueToSpell(kCat);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                int64 const after = Read(reads, "after");
                bool const staged = Read(reads, "formShown") == 1 && Read(reads, "changed") == 1;
                ok = staged && after == 1;
                return std::string("under=") + (staged ? "other" : "unchanged") + ",after=" +
                       (after == 1 ? "form" : after == 2 ? "native" : "other");
            }

        private:
            static constexpr uint32 kCat = 768;
            static constexpr uint32 kSkeleton = 16591;
        };

        /**
         * S3483 `aura-resilience-once`: a mage and a second player, both with resilience. A tick of 1000 (the amount
         * set by call, no chance to crit) is read for the mage's Ignite (12654) on the other, for his Corruption
         * (172) on the other, which resilience cuts, and for Corruption on himself. OK at
         * `ignite=1000,other=cut,self=1000`; a build that takes resilience at every tick of a player reads
         * `ignite=` and `self=` below 1000.
         */
        class ResilienceOnce : public AuraLifeScenario
        {
        public:
            ResilienceOnce() : AuraLifeScenario("aura-resilience-once", 3483, "resilienceOnce", CLASS_MAGE) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& /*p*/) override
            {
                m_other = ObjectGuid();
                float const y = P0.y + kSideYards;
                Load(P0.x, y);
                if (Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_WARRIOR))
                {
                    other->SetLevel(85);
                    other->InitStatsForLevel(true);
                    m_other = other->GetObjectGuid();
                }
            }

            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                Player* other = sPlayerRegistry.Find(m_other);
                if (!other)
                {
                    return;
                }
                p.ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilience, true);
                other->ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilience, true);
                uint16 const fire = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                uint16 const shadow = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_SHADOW);
                float const fireCrit = p.GetFloatValue(fire), shadowCrit = p.GetFloatValue(shadow);
                p.SetFloatValue(fire, -100.0f);
                p.SetFloatValue(shadow, -100.0f);
                reads["ignite"] = Tick(p, *other, kIgnite);
                reads["other"] = Tick(p, *other, kCorruption);
                reads["self"] = Tick(p, p, kCorruption);
                p.SetFloatValue(fire, fireCrit);
                p.SetFloatValue(shadow, shadowCrit);
                p.ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilience, false);
                other->ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilience, false);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                int64 const other = Read(reads, "other");
                bool const cut = other > 0 && other < 1000;
                ok = Read(reads, "ignite") == 1000 && cut && Read(reads, "self") == 1000;
                return Field(reads, "ignite") + ",other=" + (cut ? "cut" : std::to_string(other)) + "," +
                       Field(reads, "self");
            }

        private:
            static constexpr uint32 kIgnite = 12654;
            static constexpr uint32 kCorruption = 172;
            static constexpr int32 kResilience = 2000;
            static constexpr float kSideYards = 5.0f;

            /// The health `victim` loses to the first tick of `spell` from `caster`, its amount set to 1000.
            static int64 Tick(Player& caster, Player& victim, uint32 spell)
            {
                PutAura(&victim, spell, &caster);
                SpellAuraHolder* holder = victim.Auras().GetSpellAuraHolder(spell);
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!aura)
                {
                    return -1;
                }
                aura->GetModifier()->m_amount = 1000;
                victim.SetHealth(victim.GetMaxHealth());
                int64 lost = 0;
                while (!lost && holder->GetAuraDuration() > 0)
                {
                    holder->UpdateHolder(kUpdateMs);
                    lost = int64(victim.GetMaxHealth()) - int64(victim.GetHealth());
                }
                victim.Auras().RemoveAurasDueToSpell(spell);
                victim.SetHealth(victim.GetMaxHealth());
                return lost;
            }

            ObjectGuid m_other;
        };

        /**
         * S3484 `aura-full-health-tick-log`: the priest at full health holds Rejuvenation (774), no chance to crit,
         * which runs one period. `logs` counts the periodic aura logs sent, `heal` and `overheal` are the last one's.
         * OK at `logs=1,overheal=all`; a build that sends nothing for a unit at full health reads `logs=0`.
         */
        class FullHealthTickLog : public AuraLifeScenario
        {
        public:
            FullHealthTickLog() : AuraLifeScenario("aura-full-health-tick-log", 3484, "fullHealthLog") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                uint16 const sheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_NATURE);
                float const crit = p.GetFloatValue(sheet);
                p.SetFloatValue(sheet, -100.0f);
                PutAura(&p, kRejuvenation);
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kRejuvenation))
                {
                    p.SetHealth(p.GetMaxHealth());
                    size_t const from = m_rec.Packets().size();
                    Run(*holder, 3000);
                    int64 logs = 0;
                    std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                    for (size_t i = from; i < packets.size(); ++i)
                    {
                        if (packets[i].opcode != SMSG_PERIODICAURALOG)
                        {
                            continue;
                        }
                        std::vector<uint8> const& data = packets[i].payload;
                        size_t pos = SkipPackedGuid(data, SkipPackedGuid(data, 0));
                        if (pos + 20 <= data.size() && Word(data, pos) == kRejuvenation)
                        {
                            ++logs;
                            reads["heal"] = Word(data, pos + 12);
                            reads["overheal"] = Word(data, pos + 16);
                        }
                    }
                    reads["logs"] = logs;
                }
                p.Auras().RemoveAurasDueToSpell(kRejuvenation);
                p.SetFloatValue(sheet, crit);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                bool const all = Read(reads, "heal") > 0 && Read(reads, "overheal") == Read(reads, "heal");
                ok = Read(reads, "logs") == 1 && all;
                return Field(reads, "logs") + ",overheal=" + (all ? "all" : "none") + "," + Field(reads, "heal");
            }

        private:
            static constexpr uint32 kRejuvenation = 774;

            static size_t SkipPackedGuid(std::vector<uint8> const& data, size_t pos)
            {
                if (pos >= data.size())
                {
                    return data.size();
                }
                uint8 bits = data[pos++];
                for (; bits; bits >>= 1)
                {
                    pos += bits & 1;
                }
                return pos;
            }

            static uint32 Word(std::vector<uint8> const& data, size_t pos)
            {
                return uint32(data[pos]) | uint32(data[pos + 1]) << 8 | uint32(data[pos + 2]) << 16 |
                       uint32(data[pos + 3]) << 24;
            }
        };

        /**
         * S3485 `aura-bold-mana-fraction`: a level 85 paladin holds Judgements of the Bold's mana aura (89906: 25% of
         * base mana over 10 ticks), his mana set to 0 before each update so that every tick is read. OK at
         * `base=23422,first=585/586,ticks=10,total=5855`; a build that rounds each tick alone reads `586/586` and
         * 5860.
         */
        class BoldManaFraction : public AuraLifeScenario
        {
        public:
            BoldManaFraction() : AuraLifeScenario("aura-bold-mana-fraction", 3485, "boldMana", CLASS_PALADIN) {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                reads["base"] = p.GetCreateMana();
                PutAura(&p, kBold, &p);
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kBold);
                if (!holder)
                {
                    return;
                }
                uint32 const mana = p.GetPower(POWER_MANA);
                int64 ticks = 0, total = 0;
                while (holder->GetAuraDuration() > 0)
                {
                    p.SetPower(POWER_MANA, 0);
                    holder->UpdateHolder(kUpdateMs);
                    if (uint32 const gained = p.GetPower(POWER_MANA))
                    {
                        if (ticks < 2)
                        {
                            reads[ticks ? "second" : "first"] = gained;
                        }
                        ++ticks;
                        total += gained;
                    }
                }
                reads["ticks"] = ticks;
                reads["total"] = total;
                p.Auras().RemoveAurasDueToSpell(kBold);
                p.SetPower(POWER_MANA, mana);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "base") == 23422 && Read(reads, "first") == 585 && Read(reads, "second") == 586 &&
                     Read(reads, "ticks") == 10 && Read(reads, "total") == 5855;
                return Field(reads, "base") + ",first=" + std::to_string(Read(reads, "first")) + "/" +
                       std::to_string(Read(reads, "second")) + "," + Field(reads, "ticks") + "," + Field(reads, "total");
            }

        private:
            static constexpr uint32 kBold = 89906;
        };

        /**
         * S3761 `aura-stamina-percent-health`: the priest at half health takes Blood Presence (48263: Stamina +8%) and
         * Bear Form's passive (1178: Stamina +20%), each alone, and loses it again. `presence` reads the health gained
         * under it / left after it, `bear` the share of health in whole percent under it / after it. OK at
         * `presence=0/0,bear=50/50`; a build that keeps the share of health for every such spell gives him health under
         * the presence.
         */
        class StaminaPercentHealth : public AuraLifeScenario
        {
        public:
            StaminaPercentHealth() : AuraLifeScenario("aura-stamina-percent-health", 3761, "staminaHealth") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                p.SetHealth(p.GetMaxHealth() / 2);
                int64 const before = p.GetHealth();
                PutAura(&p, kBloodPresence);
                reads["presenceUp"] = int64(p.GetHealth()) - before;
                p.Auras().RemoveAurasDueToSpell(kBloodPresence);
                reads["presenceLeft"] = int64(p.GetHealth()) - before;

                p.SetHealth(p.GetMaxHealth() / 2);
                PutAura(&p, kBearPassive);
                reads["bearUnder"] = Share(p);
                p.Auras().RemoveAurasDueToSpell(kBearPassive);
                reads["bearAfter"] = Share(p);
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "presenceUp") == 0 && Read(reads, "presenceLeft") == 0 &&
                     Read(reads, "bearUnder") == 50 && Read(reads, "bearAfter") == 50;
                return "presence=" + std::to_string(Read(reads, "presenceUp")) + "/" +
                       std::to_string(Read(reads, "presenceLeft")) + ",bear=" +
                       std::to_string(Read(reads, "bearUnder")) + "/" + std::to_string(Read(reads, "bearAfter"));
            }

        private:
            static constexpr uint32 kBloodPresence = 48263;
            static constexpr uint32 kBearPassive = 1178;

            static int64 Share(Player& p)
            {
                return int64(std::lround(100.0 * p.GetHealth() / p.GetMaxHealth()));
            }
        };
    }

    namespace
    {
        /**
         * S3766 `aura-plate-stamina-kept`: a protection warrior in full plate, at full health under Plate
         * Specialization (86535: Stamina +5%), has his armor specializations read again, as each item swap does.
         * `amount` is the aura's percent, `lost` the health it cost. OK at `amount=5,lost=0`.
         */
        class PlateStaminaKept : public AuraLifeScenario
        {
        public:
            PlateStaminaKept() : AuraLifeScenario("aura-plate-stamina-kept", 3766, "plateStamina", CLASS_WARRIOR) {}

        protected:
            /// One rank of the first protection talent, which names the tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
                {
                    TalentEntry const* talent = sTalentStore.LookupEntry(i);
                    if (talent && talent->TabID == kProtection && talent->TierID == 0)
                    {
                        return { { talent->ID, 0 } };
                    }
                }
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // the passives of a level 85 protection warrior that can proc, and what they cast
                    // 5301: 49 fields, fnv de636d32
                    { 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    { 5302, { { "absent", 1 } } },
                    // 32215: 26 fields, fnv 661fa801
                    { 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32216: 26 fields, fnv ba87eed9
                    { 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 50685: 49 fields, fnv e5bfd97a
                    { 50685, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 86627: 26 fields, fnv 43f4dfba
                    { 86627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29144: 72 fields, fnv 37ace947
                    { 29144, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 51 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 93098: 26 fields, fnv 2a1aaa36
                    { 93098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                p.learnSpell(kPlateMail, false);
                for (uint8 slot = EQUIPMENT_SLOT_HEAD; slot <= EQUIPMENT_SLOT_HANDS; ++slot)
                {
                    p.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);    // a new character's own clothes
                }
                for (uint32 item : kPlate)
                {
                    GiveItem(&p, item);
                }
                p.learnSpell(kPlateSpecialization, false);
                p.UpdateArmorSpecializations();
                Aura* aura = p.Auras().GetAura(kProtectionStamina, EFFECT_INDEX_0);
                reads["amount"] = aura ? aura->GetModifier()->m_amount : -1;
                p.SetHealth(p.GetMaxHealth());
                p.UpdateArmorSpecializations();
                reads["lost"] = int64(p.GetMaxHealth()) - int64(p.GetHealth());
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "amount") == 5 && Read(reads, "lost") == 0;
                return Field(reads, "amount") + "," + Field(reads, "lost");
            }

        private:
            static constexpr uint32 kProtection = 845;
            static constexpr uint32 kPlateMail = 750;
            static constexpr uint32 kPlateSpecialization = 86526;
            static constexpr uint32 kProtectionStamina = 86535;
            /// Head, shoulders, chest, waist, legs, feet, wrists and hands.
            static constexpr uint32 kPlate[] = { 8142, 8144, 8157, 8140, 8162, 8141, 8137, 8139 };
        };

        /**
         * S3762 `aura-metamorphosis-casts`: a warlock in Metamorphosis (47241, whose boosts put on 54879) asks
         * Spell::CheckCast of his spells. `refused` names those of Summon Infernal (1122), Demon Soul (77801), Shadow
         * Ward (6229), Nether Ward (91711), Dark Intent (80398) and Soul Swap: Exhale (86213) it refuses for his form
         * (SPELL_FAILED_NOT_SHAPESHIFT), `mount` whether it so refuses Felsteed (5784). OK at `refused=none,mount=1`.
         */
        class MetamorphosisCasts : public AuraLifeScenario
        {
        public:
            MetamorphosisCasts() : AuraLifeScenario("aura-metamorphosis-casts", 3762, "demonCasts", CLASS_WARLOCK) {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                PutAura(&p, kMetamorphosis);
                reads["form"] = p.GetShapeshiftForm();
                for (uint32 spell : kSpells)
                {
                    reads["spell" + std::to_string(spell)] = Refused(p, spell);
                }
                reads["mount"] = Refused(p, kFelsteed);
                p.Auras().RemoveAurasDueToSpell(kMetamorphosis);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                std::string refused;
                for (uint32 spell : kSpells)
                {
                    if (Read(reads, "spell" + std::to_string(spell)) != 0)
                    {
                        refused += (refused.empty() ? "" : "+") + std::to_string(spell);
                    }
                }
                ok = refused.empty() && Read(reads, "mount") == 1 && Read(reads, "form") == FORM_METAMORPHOSIS;
                return "refused=" + (refused.empty() ? std::string("none") : refused) + "," + Field(reads, "mount") +
                       "," + Field(reads, "form");
            }

        private:
            static constexpr uint32 kSpells[] = { 1122, 77801, 6229, 91711, 80398, 86213 };
            static constexpr uint32 kFelsteed = 5784;
            static constexpr uint32 kMetamorphosis = 47241;

            static int64 Refused(Player& p, uint32 id)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(id);
                if (!info)
                {
                    return -1;
                }
                Spell spell(&p, info, false);
                spell.m_targets.setUnitTarget(&p);
                return spell.CheckCast(true) == SPELL_FAILED_NOT_SHAPESHIFT;
            }
        };

        /**
         * S3763 `aura-binding-heal-threat`: the priest, at 1 health and on a Camel's threat list, heals himself with
         * Binding Heal (32546), triggered, so both heals land on him. `perPoint` is the threat the Camel gains for a
         * point of health gained, in thousandths. OK at `perPoint=250`; without the `spell_threat` row it reads 500.
         */
        class BindingHealThreat : public AuraLifeScenario
        {
        public:
            BindingHealThreat() : AuraLifeScenario("aura-binding-heal-threat", 3763, "bindingThreat") {}

        protected:
            void Measure(Player& p, Creature& camel, St const& /*st*/, Reads& reads) override
            {
                camel.Combat().AddThreat(&p, 1000.0f);
                p.SetHealth(1);
                float const before = camel.Combat().GetThreatManager().getThreat(&p);
                p.CastSpell(&p, kBindingHeal, true);
                float const gained = camel.Combat().GetThreatManager().getThreat(&p) - before;
                int64 const healed = int64(p.GetHealth()) - 1;
                reads["healed"] = healed;
                reads["perPoint"] = healed > 0 ? int64(std::lround(1000.0 * gained / healed)) : -1;
                camel.Combat().GetThreatManager().clearReferences();
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "perPoint") == 250;
                return Field(reads, "perPoint") + "," + Field(reads, "healed");
            }

        private:
            static constexpr uint32 kBindingHeal = 32546;
        };
        /**
         * S3765 `aura-world-pet-and-skin-rows`: two world rows read from the stores. `hp14`/`mana14` are the Water
         * Elemental's (510) level stats at 14, `rising` whether neither ever falls from level 1 to 85, `skin` the
         * Hammerhead Shark's (5185) skinning table. OK at `hp14=55,mana14=234,rising=1,skin=1022`.
         */
        class WorldPetAndSkinRows : public AuraLifeScenario
        {
        public:
            WorldPetAndSkinRows() : AuraLifeScenario("aura-world-pet-and-skin-rows", 3765, "worldRows") {}

        protected:
            void Measure(Player& /*p*/, Creature& /*camel*/, St const& /*st*/, Reads& reads) override
            {
                uint32 health = 0;
                uint32 mana = 0;
                reads["rising"] = 1;
                for (uint32 level = 1; level <= 85; ++level)
                {
                    PetLevelInfo const* info = sObjectMgr.GetPetLevelInfo(510, level);
                    if (!info || info->health < health || info->mana < mana)
                    {
                        reads["rising"] = 0;
                    }
                    if (info)
                    {
                        health = info->health;
                        mana = info->mana;
                    }
                    if (info && level == 14)
                    {
                        reads["hp14"] = info->health;
                        reads["mana14"] = info->mana;
                    }
                }
                CreatureInfo const* shark = ObjectMgr::GetCreatureTemplate(5185);
                reads["skin"] = shark ? shark->SkinningLootId : 0;
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "hp14") == 55 && Read(reads, "mana14") == 234 && Read(reads, "rising") == 1 &&
                     Read(reads, "skin") == 1022;
                return Field(reads, "hp14") + "," + Field(reads, "mana14") + "," + Field(reads, "rising") + "," +
                       Field(reads, "skin");
            }
        };

    }

    void RegisterAuraLifeScenarios(Runner& r)
    {
        r.Register(new PercentHealthEnd());
        r.Register(new StealCaster());
        r.Register(new SavedPeriodPhase());
        r.Register(new ScriptRefreshTicks());
        r.Register(new StateLostOwnOnly());
        r.Register(new SlowAllAttackTime());
        r.Register(new GlyphFearRoot());
        r.Register(new NaaruShare());
        r.Register(new ClasslessDotDonePercent());
        r.Register(new FlatBeforePercent());
        r.Register(new PercentStatToggle());
        r.Register(new FormLeftBareHands());
        r.Register(new TransformEndInForm());
        r.Register(new ResilienceOnce());
        r.Register(new FullHealthTickLog());
        r.Register(new BoldManaFraction());
        r.Register(new StaminaPercentHealth());
        r.Register(new MetamorphosisCasts());
        r.Register(new PlateStaminaKept());
        r.Register(new BindingHealThreat());
        r.Register(new WorldPetAndSkinRows());
    }
}
