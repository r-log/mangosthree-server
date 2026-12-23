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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/gameobject/GameObject.h"
#include "Time/GameTime.h"
#include "State.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "wire/TeleportCodec.h"
#include "entities/creature/Pet.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "spells/pipeline/Spell.h"
#include "maps/GridMap.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulburn.cpp
 * @brief The warlock's Soulburn scenarios, orders 1306 to 1308: the Soulburn the summons and Soul Fire use up, the
 * Healthstone and what Soulburn adds to it, and Demonic Circle with its Teleport.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock with no talents and 3 Soul Shards, the Soulburn spells'
         * ids and the reads of his Soulburn. Each casts its spells through the cast handler's calls (CastAsHandler), so the
         * cast starts as a player's cast does: its cast time, its costs and the scripts that run when a cast begins.
         */
        class WarlockSoulburnScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulburnScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSoulburn = 74434;          ///< Soulburn: 15 s, 1 Soul Shard, 45 s cooldown
            static constexpr uint32 kSoulburnDummy = 93312;     ///< Soulburn Dummy: the aura that comes and goes with it
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// Soulburn's two fingerprints appended to `prints`.
            static void AppendSoulburnPrints(std::vector<SpellPrint>& prints)
            {
                std::vector<SpellPrint> const own = {
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int32 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(index) : 0;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The cast time in ms of the spell in his generic slot: 0 right after an instant cast (its finished Spell stays
            /// in the slot until the next update), -1 when he is casting none.
            static int64 CastingMs(Player const* p)
            {
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast ? int64(cast->GetCastTime()) : -1;
            }

            /// The entry of the demon he has; 0 when he has none.
            static int64 DemonEntryOf(Player const* p)
            {
                Pet const* demon = p->GetPet();
                return demon ? int64(demon->GetEntry()) : 0;
            }

            /// A cast time as the line prints it: `ms`, or `0` for an instant cast that `proved` itself (the cast's own
            /// effect was seen), and `refused` for a cast that was not made at all.
            static std::string CastText(int64 ms, bool proved)
            {
                if (ms > 0)
                {
                    return std::to_string(ms);
                }
                return proved ? "0" : "refused";
            }

            /// 1 when `value` is `want`, else 0, for a read that was not made counted as 0.
            static int64 Is(int64 value, int64 want)
            {
                return value == want ? 1 : 0;
            }
        };

        /**
         * S1306 `warlock-soulburn`: the first summon, Soul Fire, Healthstone or Demonic Circle: Teleport that he casts
         * with Soulburn up uses it up (and the companion aura with it), and the summons and Soul Fire are instant while he
         * holds it. A level 85 human warlock with no talents, 3 Soul Shards and Precision (13843, put on him by call, so
         * that Soul Fire cannot miss), a Camel 10 yards ahead, and the spells Soulburn (74434), Summon Imp (688), Summon
         * Felhunter (691) and Soul Fire (6353) learned. His mana is set to its maximum before each cast. The casts are the
         * cast handler's (CastAsHandler), so each begins as a player's does. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soulburn;
         *  2. at 1.0 s: Summon Felhunter, with Soulburn up;
         *  3. at 3.0 s: his Felhunter ended by call (EndSummonedDemon: a summon over a demon would save it as a row of its
         *     own), then Summon Imp, begun with Soulburn gone;
         *  4. at 9.5 s, after a cast of 6 s: his Imp ended by call, Soulburn's cooldown taken off him by call (45 s, which
         *     the stepped clock does not run down), Soulburn again;
         *  5. at 10.5 s: Soul Fire at the Camel, with Soulburn up;
         *  6. at 12.5 s: Soul Fire again, begun with Soulburn gone;
         *  7. at 17.5 s: the Camel's health read once more.
         * Every cast time is the one the Spell holds right after the cast call (Spell::GetCastTime); a cast that is
         * instant has finished by then, and counts as made only when its own effect was seen (the demon, the Camel's
         * health falling).
         *
         * `soulburn`: `soulburn=dummy=<1 when he holds 93312 and 74434 together right after Soulburn>,summon=<the
         * Felhunter's cast time in ms>/<1 when he holds 74434 right after>,next=<the Imp's cast time in ms>,
         * soulFire=<Soul Fire's cast time in ms>/<1 when he holds 74434 right after>,next=<the second Soul Fire's cast
         * time in ms>`; a cast that was not made reads `refused`. OK at `dummy=1,summon=0/0,next=6000,soulFire=0/0,
         * next=4000`: 93312 comes with Soulburn, both are gone as the first summon and the first Soul Fire begin, and the
         * next of each takes its whole time (Summon Imp 6 s, Soul Fire 4 s, no haste staged). The master casts no 93312
         * and keeps 74434 through both, so its next summon and Soul Fire are instant: `dummy=0,summon=0/1,next=0,
         * soulFire=0/1,next=0` (BUG).
         */
        class WarlockSoulburn : public WarlockSoulburnScenario
        {
        public:
            WarlockSoulburn() : WarlockSoulburnScenario("warlock-soulburn", 1306, "soulburn") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kSoulburn, kSummonImp, kSummonFelhunter, kSoulFire };
            }

            void AfterStage(Player& p) override
            {
                StageShards(p, 3);
                PutAura(&p, kPrecision);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call; Precision (" +
                           U(kPrecision) + ") put on him by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFelhunterAtMs - kSoulburnAtMs), Wait(kImpAtMs - kFelhunterAtMs), Wait(kAgainAtMs - kImpAtMs),
                         Wait(kFireAtMs - kAgainAtMs), Wait(kFireAgainAtMs - kFireAtMs), Wait(kEndAtMs - kFireAgainAtMs),
                         Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints;
                AppendSoulburnPrints(prints);
                std::vector<SpellPrint> const own = {
                    // 688: 26 fields, fnv 58613417
                    { 688, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 416 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 697: 26 fields, fnv 4ab8d6e6
                    { 697, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1860 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 712: 26 fields, fnv 51633feb
                    { 712, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1863 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 691: 26 fields, fnv 5379f7cf
                    { 691, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 417 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                for (Demon demon : { DEMON_IMP, DEMON_VOIDWALKER, DEMON_SUCCUBUS, DEMON_FELHUNTER, DEMON_FELGUARD })
                {
                    AppendDemonPrints(prints, demon);
                }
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
                    if (k == kSoulburnStep || k == kAgainStep)
                    {
                        reads["both"] = Holds(p, kSoulburn) && Holds(p, kSoulburnDummy) ? 1 : 0;
                        m_rec.Note("at the read: his " + U(kSoulburn) + " " + HolderOf(p, kSoulburn) + ", his " + U(kSoulburnDummy) + " " +
                                   HolderOf(p, kSoulburnDummy));
                    }
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kSoulburnStep || k == kAgainStep)
                {
                    if (k == kAgainStep)
                    {
                        reads["pet"] = DemonEntryOf(p);
                        reads["casting"] = CastingMs(p);
                        m_rec.Note(std::string("the Imp's cast is over: his demon is ") + (reads["pet"] == kImpEntry ? "the Imp" : "not the Imp") +
                                   "; he is " + (reads["casting"] < 0 ? "casting nothing" : "still casting"));
                        EndSummonedDemon(p);
                        p->Casting().RemoveSpellCooldown(kSoulburn, true);
                        m_rec.Note("his Imp ended by call, his cooldown of " + U(kSoulburn) + " taken off by call");
                    }
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    reads["shards"] = int64(Shards(*p));
                    m_rec.Note("he casts Soulburn: spell " + U(uint32(reads["cast"])) + ", his shards " + U(Shards(*p)) + "; 74434 " +
                               HolderOf(p, kSoulburn) + ", 93312 " + HolderOf(p, kSoulburnDummy));
                }
                else if (k == kFelhunterStep || k == kImpStep)
                {
                    if (k == kImpStep)
                    {
                        reads["ended"] = DemonEntryOf(p);
                        EndSummonedDemon(p);
                        m_rec.Note(std::string("his Felhunter ended by call (it was ") + (reads["ended"] == kFelhunterEntry ? "his demon" : "not his demon") + ")");
                    }
                    uint32 const spell = k == kFelhunterStep ? kSummonFelhunter : kSummonImp;
                    reads["held"] = Holds(p, kSoulburn);
                    reads["cast"] = int64(CastAsHandler(p, spell, p, uint8(k + 1)));
                    reads["castMs"] = CastingMs(p);
                    reads["heldAfter"] = Holds(p, kSoulburn);
                    reads["pet"] = DemonEntryOf(p);
                    m_rec.Note("he casts " + U(spell) + " with 74434 " + (reads["held"] ? "held" : "not held") + ": cast " + U(uint32(reads["cast"])) +
                               ", cast time " + std::to_string(reads["castMs"]) + " ms (-1: none under way), 74434 after " +
                               (reads["heldAfter"] ? "held" : "gone") + ", 93312 after " + (Holds(p, kSoulburnDummy) ? "held" : "gone") +
                               ", his demon " + (reads["pet"] ? U(uint32(reads["pet"])) : std::string("none")));
                }
                else if (k == kFireStep || k == kFireAgainStep)
                {
                    if (k == kFireAgainStep)
                    {
                        reads["hitFirst"] = int64(camel->GetHealth()) < Kept(st, kFireStep, "camelBefore") ? 1 : 0;
                    }
                    reads["held"] = Holds(p, kSoulburn);
                    reads["camelBefore"] = int64(camel->GetHealth());
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    reads["castMs"] = CastingMs(p);
                    reads["heldAfter"] = Holds(p, kSoulburn);
                    m_rec.Note("he casts Soul Fire with 74434 " + std::string(reads["held"] ? "held" : "not held") + ": cast " + U(uint32(reads["cast"])) +
                               ", cast time " + std::to_string(reads["castMs"]) + " ms (-1: none under way), 74434 after " +
                               (reads["heldAfter"] ? "held" : "gone") + ", the Camel's health " + U(uint32(reads["camelBefore"])));
                }
                else
                {
                    reads["camelAfter"] = int64(camel->GetHealth());
                    reads["hitSecond"] = int64(camel->GetHealth()) < Kept(st, kFireAgainStep, "camelBefore") ? 1 : 0;
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool const dummy = Kept(st, kSoulburnStep, "both") == 1;
                bool const feltMade = Kept(st, kFelhunterStep, "pet") == kFelhunterEntry;
                bool const impMade = Kept(st, kAgainStep, "pet") == kImpEntry;
                bool const fireHit = Kept(st, kFireAgainStep, "hitFirst") == 1;
                bool const fireAgainHit = Kept(st, kEndStep, "hitSecond") == 1;
                std::string const summon = CastText(Kept(st, kFelhunterStep, "castMs"), feltMade);
                std::string const next = CastText(Kept(st, kImpStep, "castMs"), impMade);
                std::string const fire = CastText(Kept(st, kFireStep, "castMs"), fireHit);
                std::string const fireNext = CastText(Kept(st, kFireAgainStep, "castMs"), fireAgainHit);
                std::string const value = std::string("soulburn=dummy=") + (dummy ? "1" : "0") + ",summon=" + summon + "/" +
                                          std::to_string(Kept(st, kFelhunterStep, "heldAfter")) + ",next=" + next + ",soulFire=" + fire + "/" +
                                          std::to_string(Kept(st, kFireStep, "heldAfter")) + ",next=" + fireNext;
                bool const ok = dummy && summon == "0" && Kept(st, kFelhunterStep, "heldAfter") == 0 && next == "6000" && fire == "0" &&
                                Kept(st, kFireStep, "heldAfter") == 0 && fireNext == "4000";
                std::string const detail =
                    "Soulburn (" + U(kSoulburn) + ") brings Soulburn Dummy (" + U(kSoulburnDummy) + "), and both go as his first Summon Felhunter (" +
                    U(kSummonFelhunter) + ") begins, which is instant; the next Summon Imp (" + U(kSummonImp) + ") takes its 6 s; with Soulburn again both go as " +
                    "Soul Fire (" + U(kSoulFire) + ") begins, instant, and the next Soul Fire takes its 4 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonImp = 688;
            static constexpr uint32 kSummonFelhunter = 691;
            static constexpr uint32 kSoulFire = 6353;

            static constexpr uint32 kSoulburnAtMs = 300;        ///< the first step's act, as the base schedules it
            static constexpr uint32 kFelhunterAtMs = 1000;
            static constexpr uint32 kImpAtMs = 3000;            ///< after the Felhunter's global cooldown (1.5 s)
            static constexpr uint32 kAgainAtMs = 9500;          ///< after the Imp's cast of 6 s
            static constexpr uint32 kFireAtMs = 10500;
            static constexpr uint32 kFireAgainAtMs = 12500;
            static constexpr uint32 kEndAtMs = 17500;           ///< after the second Soul Fire's 4 s
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 7;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kFelhunterStep = 1;
            static constexpr uint32 kImpStep = 2;
            static constexpr uint32 kAgainStep = 3;
            static constexpr uint32 kFireStep = 4;
            static constexpr uint32 kFireAgainStep = 5;
            static constexpr uint32 kEndStep = 6;
        };

        /**
         * S1307 `warlock-healthstone`: the Healthstone heals 45 percent of the base health of a level 85 warlock (the
         * client's gtOCTBaseHPByClass for class 9, whoever uses the stone), Glyph of Healthstone gives 30 percent more,
         * and with Soulburn the user holds 79437, 20 percent more maximum health for 8 s, with Soulburn gone. A level 85
         * human warlock with no talents and 3 Soul Shards; his health is set to half of his maximum by call before each
         * use and the stone's cooldown taken off him by call (the stepped clock does not run it down); the stone's spell
         * is cast through the cast handler (the item's use would fire achievement 812's USE_ITEM criteria, which the
         * closure does not model). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Create Healthstone (6201), a cast of 3 s;
         *  2. at 3.8 s: the stone is used;
         *  3. at 5.8 s: a new stone given by call (the first is gone: it holds one charge), Glyph of Healthstone's aura
         *     (56224) put on him by call, the stone used;
         *  4. at 7.8 s: the glyph's aura taken off, a new stone given, Soulburn cast, the stone used;
         *  5. at 9.8 s: his 79437 read once more.
         * The heal of each use is the amount of the SMSG_SPELLHEALLOG packet of 6262 about him in the step's windows.
         *
         * `healthstone`: `healthstone=heal=<amount>,glyph=<amount>,soulburn=<amount>,boost=<79437's amount as a whole
         * percent of his maximum health before the use>%/<its full duration in ms>ms,spent=<1 when he holds no Soulburn
         * after the use>`; `boost` reads `none` when he holds no 79437. OK at heal 45 percent of the base health of class
         * 9 at level 85 (38184 in the client's data: 17183, rounded to the nearest whole), glyph that plus 30 percent as the
         * engine's spell modifier applies it (within 1), the third the first, `boost=20%/8000ms,spent=1`. The master
         * heals 45 of the effect's own value and 58 with the glyph, casts no 79437 and keeps Soulburn:
         * `heal=45,glyph=58,soulburn=45,boost=none,spent=0` (BUG).
         */
        class WarlockHealthstone : public WarlockSoulburnScenario
        {
        public:
            WarlockHealthstone() : WarlockSoulburnScenario("warlock-healthstone", 1307, "healthstone") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCreateHealthstone, kSoulburn, kHealthstone }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                StageShards(p, 3);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstUseAtMs - kCreateAtMs), Wait(kGlyphUseAtMs - kFirstUseAtMs), Wait(kBurnUseAtMs - kGlyphUseAtMs),
                         Wait(kEndAtMs - kBurnUseAtMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints;
                AppendSoulburnPrints(prints);
                std::vector<SpellPrint> const own = {
                    // 6201: 26 fields, fnv 2c4aaf6e
                    { 6201, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6262: 26 fields, fnv fbb5c1b1
                    { 6262, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56224: 26 fields, fnv 2e4fa864
                    { 56224, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79437: 26 fields, fnv aa8f2350
                    { 79437, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kBurnStep || k == kEndStep)
                    {
                        ReadBoost(reads, p);
                    }
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kCreateStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kCreateHealthstone, p, uint8(k + 1)));
                    m_rec.Note("he casts Create Healthstone: spell " + U(uint32(reads["cast"])) + ", cast time " + std::to_string(CastingMs(p)) + " ms");
                }
                else if (k == kEndStep)
                {
                    ReadBoost(reads, p);
                }
                else
                {
                    if (k == kFirstStep)
                    {
                        reads["made"] = p->GetInventoryMgr().GetItemByEntry(kStone) ? 1 : 0;
                        m_rec.Note(std::string("Create Healthstone's stone is ") + (reads["made"] ? "in his bags" : "not in his bags"));
                    }
                    else
                    {
                        reads["given"] = GiveItem(p, kStone) ? 1 : 0;
                    }
                    if (k == kGlyphStep)
                    {
                        PutAura(p, kGlyph);
                    }
                    if (k == kBurnStep)
                    {
                        p->Auras().RemoveAurasDueToSpell(kGlyph);
                        p->Casting().RemoveSpellCooldown(kSoulburn, true);
                        reads["soulburn"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                        reads["held"] = Holds(p, kSoulburn);
                        m_rec.Note("he casts Soulburn: spell " + U(uint32(reads["soulburn"])) + ", his 74434 " + HolderOf(p, kSoulburn));
                    }
                    reads["glyph"] = Holds(p, kGlyph);
                    p->Casting().RemoveSpellCooldown(kHealthstone, true);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["maxBefore"] = int64(p->GetMaxHealth());
                    reads["healthBefore"] = int64(p->GetHealth());
                    reads["used"] = int64(CastAsHandler(p, kHealthstone, p, uint8(k + 1)));
                    reads["healthAfter"] = int64(p->GetHealth());
                    reads["heldAfter"] = Holds(p, kSoulburn);
                    m_rec.Note(std::string("he uses the stone with the glyph's aura ") + (reads["glyph"] ? "held" : "not held") + ", his health " +
                               U(uint32(reads["healthBefore"])) + " of " + U(uint32(reads["maxBefore"])) + " before and " + U(uint32(reads["healthAfter"])) +
                               " after, 74434 after " + (reads["heldAfter"] ? "held" : "gone"));
                    if (k == kBurnStep)
                    {
                        ReadBoost(reads, p);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const plain = HealOf(kFirstStep);
                int64 const glyph = HealOf(kGlyphStep);
                int64 const burn = HealOf(kBurnStep);
                int64 const amount = Kept(st, kBurnStep, "boostAmount");
                int64 const maxBefore = Kept(st, kBurnStep, "maxBefore");
                int64 const ms = Kept(st, kBurnStep, "boostMs");
                std::string boost = "none";
                bool boostOk = false;
                if (Kept(st, kBurnStep, "boostHeld") == 1 && maxBefore > 0)
                {
                    int64 const percent = (amount * 100 + maxBefore / 2) / maxBefore;
                    boost = std::to_string(percent) + "%/" + std::to_string(ms) + "ms";
                    boostOk = amount == maxBefore * DataValue(kSoulburnHealth, EFFECT_INDEX_0) / 100 && ms == 8000;
                }
                int64 const spent = Is(Kept(st, kBurnStep, "heldAfter"), 0);
                bool const stoneMade = Kept(st, kFirstStep, "made") == 1;
                int64 const expected = ExpectedHeal();
                int64 const expectedGlyph = ExpectedGlyphHeal(expected);
                std::string const value = "healthstone=heal=" + std::to_string(plain) + ",glyph=" + std::to_string(glyph) + ",soulburn=" +
                                          std::to_string(burn) + ",boost=" + boost + ",spent=" + std::to_string(spent);
                bool const ok = stoneMade && expected > 0 && plain == expected && std::llabs(glyph - expectedGlyph) <= 1 && burn == expected &&
                                boostOk && spent == 1;
                std::string const detail =
                    "the stone (" + U(kHealthstone) + ") heals " + std::to_string(DataValue(kHealthstone, EFFECT_INDEX_0)) + " percent of the base health of class 9 at " +
                    "level 85 (" + std::to_string(expected) + " here, " + std::to_string(expectedGlyph) + " with the glyph's " + std::to_string(DataValue(kGlyph, EFFECT_INDEX_0)) +
                    " percent), and with Soulburn he holds " + U(kSoulburnHealth) + " (" + std::to_string(DataValue(kSoulburnHealth, EFFECT_INDEX_0)) +
                    " percent of his maximum health, 8 s) with Soulburn gone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCreateHealthstone = 6201;
            static constexpr uint32 kHealthstone = 6262;        ///< the use of the stone
            static constexpr uint32 kGlyph = 56224;             ///< Glyph of Healthstone: +30% as a spell modifier
            static constexpr uint32 kSoulburnHealth = 79437;    ///< Soulburn: Healthstone, +20% maximum health for 8 s
            static constexpr uint32 kStone = 5512;              ///< the stone Create Healthstone makes

            static constexpr uint32 kCreateAtMs = 300;          ///< the first step's act, as the base schedules it
            static constexpr uint32 kFirstUseAtMs = 3800;       ///< after the create cast's 3 s and the global cooldown
            static constexpr uint32 kGlyphUseAtMs = 5800;
            static constexpr uint32 kBurnUseAtMs = 7800;
            static constexpr uint32 kEndAtMs = 9800;
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 5;
            static constexpr uint32 kCreateStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kGlyphStep = 2;
            static constexpr uint32 kBurnStep = 3;
            static constexpr uint32 kEndStep = 4;

            /// What a Healthstone heals at level 85 by the client's data: the use's percent of the base health of class 9
            /// at level 85, rounded to the nearest whole; 0 when the table holds no row.
            static int64 ExpectedHeal()
            {
                GtOCTBaseHPByClassEntry const* row = sGtOCTBaseHPByClassStore.LookupEntry((CLASS_WARLOCK - 1) * GT_MAX_LEVEL + 85 - 1);
                return row ? int64((uint64(row->ratio) * uint64(DataValue(kHealthstone, EFFECT_INDEX_0)) + 50) / 100) : 0;
            }

            /// `heal` with the glyph's percent as the engine's spell modifier adds it (SpellModMgr::ApplySpellMod: the
            /// float sum, the fraction cut off).
            static int64 ExpectedGlyphHeal(int64 heal)
            {
                float const value = float(heal);
                float const diff = value * float(DataValue(kGlyph, EFFECT_INDEX_0)) / 100.0f;
                return int64(value + diff);
            }

            /// 79437 on him, kept for the step: whether he holds it, its amount, and its full duration.
            static void ReadBoost(std::map<std::string, int64>& reads, Player* p)
            {
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kSoulburnHealth);
                Aura const* aura = p->Auras().GetAura(kSoulburnHealth, EFFECT_INDEX_0);
                reads["boostHeld"] = holder ? 1 : 0;
                reads["boostAmount"] = aura ? int64(aura->GetModifier()->m_amount) : 0;
                reads["boostMs"] = holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// The heal of the stone's use in step k: the amount of its SMSG_SPELLHEALLOG about him; 0 when none came.
            int64 HealOf(uint32 k) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kHealthstone &&
                        log.target == m_rec.Roles().self)
                    {
                        return int64(log.heal) + int64(log.absorb);
                    }
                }
                return 0;
            }
        };

        /**
         * S1308 `warlock-demonic-circle`: Demonic Circle: Summon (48018) puts a circle at his feet and an aura on him whose
         * tick holds 62388 on him while the circle is within 40 yards (the range of Demonic Circle: Teleport, 48020), and
         * Teleport, which needs 62388, takes him to the circle, removes his snares and, with Soulburn, gives him 79438
         * (50 percent more speed for 8 s) and uses it up. A level 85 human warlock with no talents and 3 Soul Shards. His
         * mana is set to its maximum before each cast; he is moved as his client's movement word says it (the Barrier
         * scenario's recipe), each move to the given yards from the circle along the east line through it, measured from
         * where he stood at the summon until the circle is read. Teleport's own move is a same-map teleport, which lands
         * only on the client's CMSG_MOVE_TELEPORT_ACK; at each Teleport's read the scenario sends that answer down the
         * client's handler. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Demonic Circle: Summon, a cast of 0.5 s; its aura ticks first when it lands (it starts its period at apply);
         *  2. at 2.3 s: 62388 read at the circle, then he is moved 30 yards from it;
         *  3. at 4.3 s: 62388 read at 30 yards (two ticks later), then moved 45 yards from the circle;
         *  4. at 6.3 s: 62388 read at 45 yards, then moved back to 30 yards;
         *  5. at 8.3 s: 62388 read at 30 yards, then Hamstring (1715) put on him by call, and Teleport cast;
         *  6. at 10.3 s: Soulburn cast, Teleport's cooldown (30 s) taken off him by call, then moved 30 yards from the circle;
         *  7. at 12.3 s: Teleport cast with Soulburn up;
         *  8. at 14.3 s: 79438 read once more; the summon aura taken off him by call, and 62388 read after it; the circle
         *     deleted.
         *
         * `circle`: `circle=held=<62388 at the circle>/<at 30 yards>/<at 45 yards>/<back at 30 yards>,tele1=<Hamstring
         * held before>/<held after>/<1 when he stands within 1 yard of the circle after>,tele2=<79438's full duration in
         * ms; 0 for none>/<1 when he holds Soulburn after>/<1 when he stands within 1 yard of the circle after>`. OK at
         * `held=1/1/0/1,tele1=1/0/1,tele2=8000/0/1`. The master applies no 62388 and refuses both Teleports for its
         * missing caster aura: `held=0/0/0/0,tele1=1/1/0,tele2=0/1/0` (BUG).
         */
        class WarlockDemonicCircle : public WarlockSoulburnScenario
        {
        public:
            WarlockDemonicCircle() : WarlockSoulburnScenario("warlock-demonic-circle", 1308, "circle") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCircle, kTeleport, kSoulburn }; }

            void AfterStage(Player& p) override
            {
                StageShards(p, 3);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kAtCircleMs - kCastMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs),
                         Wait(kStepMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints;
                AppendSoulburnPrints(prints);
                std::vector<SpellPrint> const own = {
                    // 48018: 49 fields, fnv 72a11fd4
                    { 48018, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 104 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 191083 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.ImplicitTarget_0", 18 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 48020: 26 fields, fnv 994556a8
                    { 48020, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60854: 26 fields, fnv 6cdd3009
                    { 60854, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 185879 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79438: 26 fields, fnv 2003aa7c
                    { 79438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17582522880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1715: 26 fields, fnv 5ca4e43e
                    { 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kBackStep || k == kSecondStep)
                    {
                        ReadLanding(reads, p);
                    }
                    if (k == kSecondStep || k == kEndStep)
                    {
                        ReadSpeed(reads, p);
                    }
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kSummonStep)
                {
                    m_cx = p->Where().X();
                    m_cy = p->Where().Y();
                    m_cz = p->Where().Z();
                    reads["cast"] = int64(CastAsHandler(p, kCircle, p, uint8(k + 1)));
                    m_rec.Note("he casts Demonic Circle: Summon: spell " + U(uint32(reads["cast"])) + ", cast time " + std::to_string(CastingMs(p)) + " ms");
                    return;
                }
                GameObject const* circle = p->Casting().GetGameObject(kCircle);
                reads["circle"] = circle ? 1 : 0;
                if (circle)
                {
                    m_cx = circle->Where().X();
                    m_cy = circle->Where().Y();
                    m_cz = circle->Where().Z();
                }
                reads["held"] = Holds(p, kReach);
                reads["yards"] = circle ? int64(Yards(p) * 100.0f) : -1;
                m_rec.Note(std::string("the circle ") + (circle ? "stands" : "is gone") + ", he is " + Shown(Yards(p)) + " yards from it, his " + U(kReach) +
                           " " + HolderOf(p, kReach));
                if (k == kAtCircleStep || k == kNearStep || k == kFarStep)
                {
                    MoveTo(st, p, k == kFarStep ? kNearYards : k == kNearStep ? kFarYards : kNearYards);
                }
                else if (k == kBackStep)
                {
                    PutAura(p, kHamstring);
                    reads["snareBefore"] = Holds(p, kHamstring);
                    reads["teleport"] = int64(CastAsHandler(p, kTeleport, p, uint8(k + 1)));
                    reads["snareAfter"] = Holds(p, kHamstring);
                    m_rec.Note("Hamstring put on him by call, he casts Teleport: spell " + U(uint32(reads["teleport"])) + ", Hamstring " +
                               (reads["snareBefore"] ? "held" : "not held") + " before and " + (reads["snareAfter"] ? "held" : "gone") +
                               " after, he is " + Shown(Yards(p)) + " yards from the circle");
                }
                else if (k == kBurnStep)
                {
                    p->Casting().RemoveSpellCooldown(kSoulburn, true);
                    p->Casting().RemoveSpellCooldown(kTeleport, true);
                    reads["soulburn"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    m_rec.Note("his cooldown of " + U(kTeleport) + " taken off by call, he casts Soulburn: spell " + U(uint32(reads["soulburn"])) +
                               ", his 74434 " + HolderOf(p, kSoulburn));
                    MoveTo(st, p, kNearYards);
                }
                else if (k == kSecondStep)
                {
                    reads["soulburnBefore"] = Holds(p, kSoulburn);
                    reads["teleport"] = int64(CastAsHandler(p, kTeleport, p, uint8(k + 1)));
                    reads["soulburnAfter"] = Holds(p, kSoulburn);
                    ReadSpeed(reads, p);
                    m_rec.Note("he casts Teleport with 74434 " + std::string(reads["soulburnBefore"] ? "held" : "not held") + ": spell " +
                               U(uint32(reads["teleport"])) + ", 74434 after " + (reads["soulburnAfter"] ? "held" : "gone") + ", 93312 after " +
                               (Holds(p, kSoulburnDummy) ? "held" : "gone") + ", he is " + Shown(Yards(p)) + " yards from the circle, his " + U(kSpeed) + " " +
                               HolderOf(p, kSpeed));
                }
                else if (k == kEndStep)
                {
                    ReadSpeed(reads, p);
                    p->Auras().RemoveAurasDueToSpell(kCircle);
                    reads["reachAfter"] = Holds(p, kReach);
                    p->Casting().RemoveGameObject(kCircle, true);
                    m_rec.Note(std::string("the summon aura taken off him by call: his ") + U(kReach) + " " + HolderOf(p, kReach) + "; the circle deleted");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const atCircle = Kept(st, kAtCircleStep, "held");
                int64 const inside = Kept(st, kNearStep, "held");
                int64 const outside = Kept(st, kFarStep, "held");
                int64 const back = Kept(st, kBackStep, "held");
                int64 const speedMs = Kept(st, kSecondStep, "speedHeld") == 1 ? Kept(st, kSecondStep, "speedMs") : 0;
                std::string const value = "circle=held=" + std::to_string(atCircle) + "/" + std::to_string(inside) + "/" + std::to_string(outside) + "/" +
                                          std::to_string(back) + ",tele1=" + std::to_string(Kept(st, kBackStep, "snareBefore")) + "/" +
                                          std::to_string(Kept(st, kBackStep, "snareAfter")) + "/" + std::to_string(Kept(st, kBackStep, "landed")) +
                                          ",tele2=" + std::to_string(speedMs) + "/" + std::to_string(Kept(st, kSecondStep, "soulburnAfter")) + "/" +
                                          std::to_string(Kept(st, kSecondStep, "landed"));
                bool const ok = Kept(st, kAtCircleStep, "circle") == 1 && atCircle == 1 && inside == 1 && outside == 0 && back == 1 &&
                                Kept(st, kBackStep, "snareBefore") == 1 && Kept(st, kBackStep, "snareAfter") == 0 && Kept(st, kBackStep, "landed") == 1 &&
                                speedMs == 8000 && Kept(st, kSecondStep, "soulburnAfter") == 0 && Kept(st, kSecondStep, "landed") == 1 &&
                                Kept(st, kEndStep, "reachAfter") == 0;
                std::string const detail =
                    "the summon (" + U(kCircle) + ") puts the circle at his feet; its tick holds " + U(kReach) + " on him at the circle and at 30 yards, drops it at 45 yards " +
                    "and holds it again at 30 yards; Teleport (" + U(kTeleport) + ") puts him within 1 yard of the circle and takes his Hamstring (" + U(kHamstring) +
                    ") off, and with Soulburn gives him " + U(kSpeed) + " for 8 s and uses Soulburn up; the summon aura taking " + U(kReach) + " with it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCircle = 48018;            ///< Demonic Circle: Summon
            static constexpr uint32 kTeleport = 48020;          ///< Demonic Circle: Teleport
            static constexpr uint32 kReach = 62388;             ///< the aura Teleport needs: a spell of the server's own table
            static constexpr uint32 kSpeed = 79438;             ///< Soulburn: Demonic Circle: +50% speed for 8 s
            static constexpr uint32 kHamstring = 1715;          ///< the snare put on him by call

            static constexpr float kNearYards = 30.0f;          ///< within the circle's 40 yards
            static constexpr float kFarYards = 45.0f;           ///< beyond them

            static constexpr uint32 kCastMs = 300;              ///< the first step's act, as the base schedules it
            static constexpr uint32 kAtCircleMs = 2300;         ///< 0.5 s of cast and a tick a second after the aura lands
            static constexpr uint32 kStepMs = 2000;             ///< two ticks between a move and the next read
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 8;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kAtCircleStep = 1;
            static constexpr uint32 kNearStep = 2;
            static constexpr uint32 kFarStep = 3;
            static constexpr uint32 kBackStep = 4;
            static constexpr uint32 kBurnStep = 5;
            static constexpr uint32 kSecondStep = 6;
            static constexpr uint32 kEndStep = 7;

            /// The circle's place, kept when a step reads it.
            float m_cx = 0.0f, m_cy = 0.0f, m_cz = 0.0f;

            /// `value` as a trace prints a distance: whole yards and hundredths.
            static std::string Shown(float value)
            {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", value);
                return buf;
            }

            /// The yards from `p` to the circle's place, in three dimensions.
            float Yards(Player const* p) const
            {
                float const dx = p->Where().X() - m_cx;
                float const dy = p->Where().Y() - m_cy;
                float const dz = p->Where().Z() - m_cz;
                return std::sqrt(dx * dx + dy * dy + dz * dz);
            }

            /// `p` moved to `yards` east of the circle's place, on the ground there, his facing kept, as his client's movement
            /// word says it: a word with no movement flags down the handler the client's own packets go down
            /// (MovementHandlers::HandleMoverRelocation, the Barrier scenario's recipe). The area there joins the areas his
            /// movement explores (QuestPlan::exploredAreas), which noPersistence reads. A same-map NearTeleportTo would wait for
            /// the client's CMSG_MOVE_TELEPORT_ACK and leave him where he stood.
            void MoveTo(St& st, Player* p, float yards)
            {
                float const x = m_cx + yards;
                Load(x, m_cy);
                float const z = Ground(x, m_cy, m_cz);
                Map* map = GetMap();
                uint32 const area = map ? map->GetTerrain()->GetAreaId(x, m_cy, z) : 0;
                if (area)
                {
                    st.plan.exploredAreas.insert(area);
                }
                MovementInfo word = p->ClientStatus();
                word.SetMovementFlags(MOVEFLAG_NONE);
                word.ChangePosition(x, m_cy, z, p->Where().Facing());
                MovementHandlers::HandleMoverRelocation(*SessionOf(*p), p, word);
                m_rec.Note("he is moved by one movement word to " + Shown(yards) + " yards from the circle: " + Shown(Yards(p)) +
                           " yards now, area " + U(area));
            }

            /// His client's answer to a near teleport: CMSG_MOVE_TELEPORT_ACK with the pending teleport's counter, down the
            /// handler the client's own packet goes down (MovementHandlers::HandleMoveTeleportAck), which lands him at the
            /// teleport's destination. A harness session has no client to send it. False when no near teleport is pending.
            static bool LandTeleport(Player* p)
            {
                if (!p->IsBeingTeleportedNear())
                {
                    return false;
                }
                // Read through a const unit, as ScenariosControl's motion reads are.
                Player const* seen = p;
                Motion::PendingChange const* pending = seen->MotionState().Pending().Get(Motion::ChangeType::Teleport);
                Wire::TeleportAck ack;
                ack.counter = pending ? pending->counter : 0;
                ack.time = GameTime::GetGameTimeMS();
                ack.guid = p->GetObjectGuid().GetRawValue();
                WorldPacket packet(CMSG_MOVE_TELEPORT_ACK, 16);
                Wire::EncodeTeleportAck(packet, ack);
                packet.rpos(0);
                packet.ResetBitReader();
                MovementHandlers::HandleMoveTeleportAck(*SessionOf(*p), packet);
                return true;
            }

            /// Teleport's landing, at the step's read: his client's answer sent for a pending near teleport (LandTeleport),
            /// then whether he stands within 1 yard of the circle.
            void ReadLanding(std::map<std::string, int64>& reads, Player* p)
            {
                bool const acked = LandTeleport(p);
                reads["landed"] = p->Casting().GetGameObject(kCircle) && Yards(p) < 1.0f ? 1 : 0;
                m_rec.Note(std::string(acked ? "his teleport acknowledged as his client would" : "no teleport pending") + ", he is " +
                           Shown(Yards(p)) + " yards from the circle" + (p->IsBeingTeleportedNear() ? ", still being teleported" : ""));
            }

            /// 79438 on him, kept for the step: whether he holds it, and its full duration.
            static void ReadSpeed(std::map<std::string, int64>& reads, Player* p)
            {
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kSpeed);
                reads["speedHeld"] = holder ? 1 : 0;
                reads["speedMs"] = holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }
        };

        /**
         * S1331 `warlock-soulburn-seed`: Soulburn, then a Seed of Corruption at Camel A with B and C eight yards to either
         * side of it, and a Shadow Bolt that takes the Seed over its threshold. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soulburn (3 shards to 2); read 0.3 s after;                                 the step lasts 1 s;
         *  2. at 1.3 s: the Seed at A (a cast of 2 s), Soulburn up; read 0.3 s after the cast call;  the step lasts 3.2 s;
         *  3. at 4.5 s: the Seed has landed (its holder and its mark read, its threshold read), the Camel's health set to
         *     its maximum by call, then Shadow Bolt at A (3 s and the flight), whose hit takes the Seed over its
         *     threshold;                                                                              the step lasts 4.5 s;
         *  4. at 9.0 s: the Seed gone, the mark, the shards, the Corruptions and the detonation's damage logs (which
         *     fell in step 3's windows) read, 1 s before the end.
         *
         * `soulburnseed=cast=<1 when he holds Soulburn>/<1 when he holds 93313>/<his shards>` read 0.3 s after the Seed's
         * cast call, `landed=<1 when A holds his Seed>/<1 when he holds 93313>` at step 3's act, `after=<the detonation's
         * damage logs of 27285 in step 3's windows>/<1 when he holds 93313>/<his shards>` at step 4's act, and
         * `corruption=<A><B><C>`, each 1 when the Camel holds his Corruption. OK at `cast=0/1/2,landed=1/1,after=3/0/3,
         * corruption=111` (the text: Soulburn is used up as the Seed begins and the client's 93313 marks him; the mark
         * stays through the landing; the detonation, which the Shadow Bolt starts, takes it, gives the shard back and puts
         * his Corruption on each of the three Camels, with three damage logs of the detonation). The master keeps Soulburn
         * up through the cast and the landing and casts no 93313, detonates at three targets and gives neither shard nor
         * Corruption: `cast=1/0/2,landed=1/0,after=3/0/2,corruption=000` (BUG).
         */
        class WarlockSoulburnSeed : public WarlockSoulburnSeedScenario
        {
        public:
            WarlockSoulburnSeed() : WarlockSoulburnSeedScenario("warlock-soulburn-seed", 1331, "soulburnseed") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulburnMs), Wait(kSeedMs), Wait(kLandedMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SeedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kSoulburnStep || k == kSeedStep)
                    {
                        KeepState(st, k, "read.", p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSoulburnStep)
                {
                    reads["cast"] = Cast(p, kSoulburn, p, k);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSeedStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kLandedStep)
                {
                    KeepState(st, k, "landed.", p);
                    reads["threshold"] = ThresholdOn(camel, p->GetObjectGuid());
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the Seed's threshold on A is " + std::to_string(reads["threshold"]) + " (-1 for no Seed); A's health set to its maximum by call; he casts Shadow Bolt at A: cast " +
                               U(uint32(reads["cast"])));
                }
                else
                {
                    KeepState(st, k, "after.", p);
                    reads["hits"] = int64(HitAmounts(kLandedStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kLandedStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 3's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
                               " (-1 for none); A " + (reads["alive"] ? "alive" : "dead"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn) && Kept(st, kSeedStep, "cast") == int64(kSeed) &&
                      Kept(st, kLandedStep, "cast") == int64(kShadowBolt) && Kept(st, kEndStep, "alive") == 1;

                // The Soulburn is a proof of the setup: held, and a shard paid for it.
                bool const setup = Kept(st, kSoulburnStep, "read.soulburn") == 1 && Kept(st, kSoulburnStep, "read.shards") == 2 &&
                                   Kept(st, kSeedStep, "pre.soulburn") == 1 && Kept(st, kSeedStep, "pre.mark") == 0;

                int64 const castSoulburn = Kept(st, kSeedStep, "read.soulburn");
                int64 const castMark = Kept(st, kSeedStep, "read.mark");
                int64 const castShards = Kept(st, kSeedStep, "read.shards");
                int64 const landedSeed = Kept(st, kLandedStep, "landed.seed");
                int64 const landedMark = Kept(st, kLandedStep, "landed.mark");
                int64 const hits = Kept(st, kEndStep, "hits");
                int64 const afterMark = Kept(st, kEndStep, "after.mark");
                int64 const afterShards = Kept(st, kEndStep, "after.shards");
                int64 const cA = Kept(st, kEndStep, "after.cA");
                int64 const cB = Kept(st, kEndStep, "after.cB");
                int64 const cC = Kept(st, kEndStep, "after.cC");
                int64 const threshold = Kept(st, kLandedStep, "threshold");
                int64 const bolt = Kept(st, kEndStep, "bolt");

                // The Shadow Bolt is the hit that took the Seed over its threshold: it is the larger of the two.
                bool const over = threshold > 0 && bolt > threshold;
                bool const detonated = Kept(st, kEndStep, "after.seed") == 0 && hits == 3;
                bool const ok = ran && setup && over && detonated && castSoulburn == 0 && castMark == 1 && castShards == 2 && landedSeed == 1 && landedMark == 1 &&
                                Kept(st, kLandedStep, "landed.soulburn") == 0 && afterMark == 0 && afterShards == 3 && cA == 1 && cB == 1 && cC == 1;

                std::string const value = "soulburnseed=cast=" + std::to_string(castSoulburn) + "/" + std::to_string(castMark) + "/" + std::to_string(castShards) +
                                          ",landed=" + std::to_string(landedSeed) + "/" + std::to_string(landedMark) + ",after=" + std::to_string(hits) + "/" +
                                          std::to_string(afterMark) + "/" + std::to_string(afterShards) + ",corruption=" + std::to_string(cA) + std::to_string(cB) +
                                          std::to_string(cC);
                std::string const detail =
                    "a Seed of Corruption (" + U(kSeed) + ") cast with Soulburn (" + U(kSoulburn) + ") up and Soulburn: Seed of Corruption (" + U(kSoulburnSeed) +
                    ") known uses Soulburn up as it begins and puts the hidden self aura " + U(kMark) + " on him, which stays through the landing; the detonation (" +
                    U(kDetonation) + "), here started by a Shadow Bolt (" + U(kShadowBolt) + ") over the Seed's threshold, takes the mark, gives the Soul Shard back and " +
                    "puts his Corruption (" + U(kCorruption) + ") on every enemy within 15 yards of the seeded Camel, the three Camels, whose three hits of the " +
                    "detonation follow; the 3.3.5 code keeps Soulburn up through the cast, puts no mark on him, and the detonation gives neither shard nor Corruption";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 1000;         ///< Soulburn at 0.3 s, no cast time
            static constexpr uint32 kSeedMs = 3200;             ///< the Seed at 1.3 s: 2 s and the flight, landed by 4.5 s
            static constexpr uint32 kLandedMs = 4500;           ///< the Shadow Bolt at 4.5 s: 3 s and the flight, landed by 9.0 s
            static constexpr uint32 kEndMs = 1000;              ///< the Corruptions' first tick comes about 3 s after the detonation, after the end
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kSeedStep = 1;
            static constexpr uint32 kLandedStep = 2;
            static constexpr uint32 kEndStep = 3;
        };
    }

    void RegisterWarlockSoulburnScenarios(Runner& r)
    {
        r.Register(new WarlockSoulburn());
        r.Register(new WarlockHealthstone());
        r.Register(new WarlockDemonicCircle());
        r.Register(new WarlockSoulburnSeed());
    }
}
