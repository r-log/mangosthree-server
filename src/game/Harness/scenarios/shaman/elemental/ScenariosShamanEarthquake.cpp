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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthquake.cpp
 * @brief Earthquake (1661): the area that shakes every second for 10 s, with a chance to knock down.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earthquake (61882), its shake (77478), its knock-down (77505) and Precision (13843), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& EarthquakePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 61882: 49 fields, fnv 421f01b1
                { 61882, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 674 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 151 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77478: 49 fields, fnv 778732ca
                { 77478, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1038174126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77505: 26 fields, fnv 951f5690
                { 77505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1661 `shaman-earthquake`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Earthquake
         * (61882), and three Camels: A 10 yards ahead of him, B 4 yards beside it (so within the area's 8 yards of A's feet)
         * and C 25 yards beyond A. One step of 12.5 s whose act casts Earthquake at A's feet, triggered (the 2.5 s cast
         * and the talent are the cast's checks, which a triggered cast leaves). Before the cast Precision (13843, +6% spell
         * hit) is put on him by call, so that no shake misses a level 85 Camel. The shake (77478) is a triggered cast with no
         * visual and sends no SPELL_GO (Spell::IsNeedSendToClient), so the shakes are counted from its damage logs; each
         * knock-down (77505) is read as its SPELL_GO.
         *
         * `earthquake`: `earthquake=shakes=<damage logs at A>/<at B>/<at C>,knocks=<count>`. OK when A and B each take ten
         * hits (the area's 10 s at one every second) and C none, each hit that did not crit deals at most the shake's value
         * of the client's rule (the scaling class 7 coefficient 0.324 x the level's 1004.4879, no variance, 0.11 of his spell
         * power through his done percents, which the engine's number must hold above the bare base; the physical school is
         * reduced by the Camel's armor, so a hit is judged to deal something and at most that) and every knock-down names A
         * or B. The knock-down's 10 percent is counted, not judged. The master's 61882 ticks a dummy aura that does nothing,
         * BUG at `shakes=0/0/0`.
         */
        class ShamanEarthquake : public ShamanProofScenario
        {
        public:
            ShamanEarthquake() : ShamanProofScenario("shaman-earthquake", 1661, "earthquake") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEarthquake }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 25.0f, 0.0f } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kQuakeMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), EarthquakePrints().begin(), EarthquakePrints().end());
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
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Creature* camels[kCamels];
                bool all = st.targets.size() == kCamels;
                for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                {
                    camels[c] = Get(st.targets[c]);
                    all = all && camels[c] != NULL;
                }
                reads["camels"] = all ? 1 : 0;
                if (!all)
                {
                    m_rec.Note("the three Camels were not all spawned");
                    return;
                }
                PutAura(p, kPrecision, p);
                reads["precision"] = p->Auras().HasAura(kPrecision) ? 1 : 0;
                m_rec.Note("Precision (13843, +6% spell hit) put on him, so that no shake misses a level 85 Camel: " + HolderOf(p, kPrecision));
                SpellEntry const* shake = sSpellStore.LookupEntry(kShake);
                if (shake)
                {
                    reads["high"] = int64(p->Combat().SpellDamageBonusDone(camels[kCamelA], shake, uint32(Scaled()), SPELL_DIRECT_DAMAGE));
                }
                m_rec.Note("his spell power " + std::to_string(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NORMAL)) +
                           " (physical), the most a shake deals " + std::to_string(Kept(st, k, "high")));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kEarthquake, true);
                Geometry::Placement const feet = camels[kCamelA]->Where();
                m_rec.Note("he casts Earthquake at A's feet");
                p->CastSpell(feet.X(), feet.Y(), feet.Z(), kEarthquake, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "camels") != 1 || Kept(st, 0, "precision") != 1)
                {
                    return "BUG(staging: the step did not run, the Camels were not spawned or Precision was not on him)";
                }
                std::vector<Hurt> const logs = ShakeLogs(st, 0);
                std::vector<Emission> const knocks = EmissionsOf(st, 0, kKnockDown);
                uint32 hits[kCamels] = { 0, 0, 0 };
                int64 const high = Kept(st, 0, "high");
                bool amountsOk = high > int64(Scaled());           // the engine's number holds the 0.11 share
                std::string amounts;
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    ++hits[logs[i].camel];
                    if (!logs[i].crit)
                    {
                        amountsOk = amountsOk && logs[i].total > 0 && logs[i].total <= high + kSlack;
                    }
                    amounts += (amounts.empty() ? "" : ",") + std::string(1, char('A' + logs[i].camel)) + "=" + std::to_string(logs[i].total);
                }
                bool knockedInside = true;
                for (size_t i = 0; i < knocks.size(); ++i)
                {
                    knockedInside = knockedInside && (knocks[i].from == int(kCamelA) || knocks[i].from == int(kCamelB));
                }
                bool const ok = hits[kCamelA] == kShakes && hits[kCamelB] == kShakes && hits[kCamelC] == 0 && knockedInside && amountsOk;
                std::string const line = "shakes=" + U(hits[kCamelA]) + "/" + U(hits[kCamelB]) + "/" + U(hits[kCamelC]) +
                                         ",knocks=" + U(uint32(knocks.size()));
                std::string const detail =
                    "Earthquake (61882), cast at A's feet with Precision (13843) on him so that no shake misses, shakes (77478) once a second "
                    "for 10 s; its damage logs (the shake sends no SPELL_GO) hurt A " + U(hits[kCamelA]) + " times and B " + U(hits[kCamelB]) +
                    " times (both within 8 yards of A's feet; wanted " + U(uint32(kShakes)) + " each) and C, 25 yards away, " + U(hits[kCamelC]) +
                    " times (wanted none); each hit that did not crit dealt something and at most " + std::to_string(high) + ", which must exceed the bare " +
                    U(uint32(Scaled())) + " by the 0.11 share (" + (amountsOk ? "all did" : "not all did") +
                    "); the knock-downs (77505, 10 percent of the hits, counted and not judged) numbered " + U(uint32(knocks.size())) +
                    ", each at A or B: " + (knockedInside ? "yes" : "no") + "; the damage logs by Camel: " + (amounts.empty() ? std::string("none") : amounts);
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEarthquake = 61882;
            static constexpr uint32 kShake = 77478;
            static constexpr uint32 kKnockDown = 77505;
            static constexpr uint32 kPrecision = 13843;            ///< +6% spell hit (aura 55): no shake misses a level 85 Camel
            static constexpr uint32 kQuakeMs = 12500;
            static constexpr uint32 kSteps = 1;
            static constexpr size_t kShakes = 10;
            static constexpr size_t kCamels = 3;
            static constexpr size_t kCamelA = 0;
            static constexpr size_t kCamelB = 1;
            static constexpr size_t kCamelC = 2;
            static constexpr int64 kSlack = 3;
            /// 77478's effect 0 as the client's scaling gives it (spell scaling class 7, coefficient 0.324, no variance): the
            /// level 85 value of the class's table is 1004.4879.
            static constexpr float kLevelScale = 1004.4879f;
            static constexpr float kCoefficient = 0.324f;

            static int32 Scaled() { return int32(kCoefficient * kLevelScale); }

            /// One hit of a shake's damage log: the Camel it hurt, its total (damage, absorbed and resisted) and whether it crit.
            struct Hurt
            {
                size_t camel = 0;
                int64 total = 0;
                bool crit = false;
            };

            /// One SPELL_GO of a spell: the Camel its unit target names (-1 for none), which Camels its hit and miss lists name,
            /// and the damage logs that followed it before the next SPELL_GO.
            struct Emission
            {
                int from = -1;
                bool named[kCamels] = { false, false, false };
                std::vector<Hurt> logs;
            };

            /// Whether the list `open` (" hit=[" or " miss=[") of a decoded SPELL_GO names the role `target`.
            static bool ListNames(std::string const& go, char const* open)
            {
                size_t const at = go.find(open);
                if (at == std::string::npos)
                {
                    return false;
                }
                size_t const from = at + strlen(open);
                size_t const close = go.find(']', from);
                return close != std::string::npos && go.substr(from, close - from).find("target") != std::string::npos;
            }

            /// The damage logs of the shake (77478) at the Camels in step k's windows, in order. The shake is a triggered cast
            /// with no visual and sends no SPELL_GO (Spell::IsNeedSendToClient), so it is counted from its logs.
            std::vector<Hurt> ShakeLogs(St const& st, uint32 k) const
            {
                std::vector<Hurt> logs;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) || log.spell != kShake)
                    {
                        continue;
                    }
                    for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                    {
                        if (st.targets[c].GetRawValue() == log.target)
                        {
                            Hurt hurt;
                            hurt.camel = c;
                            hurt.total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                            hurt.crit = (log.hitInfo & 0x2) != 0;
                            logs.push_back(hurt);
                        }
                    }
                }
                return logs;
            }

            /// The SPELL_GOs of `spell` in step k's windows, in order, each with the damage logs of that spell after it.
            std::vector<Emission> EmissionsOf(St const& st, uint32 k, uint32 spell) const
            {
                std::vector<Emission> casts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    if (packet.payload.empty() || std::find(windows.begin(), windows.end(), packet.window) == windows.end())
                    {
                        continue;
                    }
                    if (packet.opcode == SMSG_SPELL_GO)
                    {
                        std::string text;
                        uint32 id = 0;
                        if (!Trace::DecodeSpellCast(true, &packet.payload[0], packet.payload.size(), m_rec.Roles(), text) ||
                            sscanf(text.c_str(), "spell=%u", &id) != 1 || id != spell)
                        {
                            continue;
                        }
                        Emission cast;
                        for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                        {
                            Trace::Roles roles = m_rec.Roles();
                            roles.target = st.targets[c].GetRawValue();
                            std::string as;
                            if (Trace::DecodeSpellCast(true, &packet.payload[0], packet.payload.size(), roles, as))
                            {
                                cast.named[c] = ListNames(as, " hit=[") || ListNames(as, " miss=[");
                                if (as.find(" target=target") != std::string::npos)
                                {
                                    cast.from = int(c);
                                }
                            }
                        }
                        casts.push_back(cast);
                    }
                    else if (packet.opcode == SMSG_SPELLNONMELEEDAMAGELOG && !casts.empty())
                    {
                        Trace::SpellDamageLog log;
                        if (!Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) || log.spell != spell)
                        {
                            continue;
                        }
                        for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                        {
                            if (st.targets[c].GetRawValue() == log.target)
                            {
                                Hurt hurt;
                                hurt.camel = c;
                                hurt.total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                                hurt.crit = (log.hitInfo & 0x2) != 0;
                                casts.back().logs.push_back(hurt);
                            }
                        }
                    }
                }
                return casts;
            }
        };
    }

    void RegisterShamanEarthquakeScenarios(Runner& r)
    {
        r.Register(new ShamanEarthquake());
    }
}
