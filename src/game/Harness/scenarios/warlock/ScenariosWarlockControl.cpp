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

#include "StagedWarlockScenario.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockControl.cpp
 * @brief The warlock's control and demon scenarios, orders 1316 to 1318: Fear with and without its glyph, Banish with a
 * second Banish and Health Funnel on a Felhunter, and Demon Soul with a Felhunter and then an Imp.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock with no talents, Precision (13843, put on him by call,
         * so that no hit can miss) and the reads of what a step's act kept (Kept, Holds, EffectsOf). The steps are waits
         * whose acts are in ReadOwn, so that a step may last as long as its casts and ticks need.
         */
        class WarlockControlScenario : public StagedWarlockScenario
        {
        public:
            WarlockControlScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kFirstAtMs = 300;           ///< the time of the first step: StagedCasterScenario::Prepare's

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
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

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// Which of the effects 0, 1 and 2 `unit`'s holder of `spell` holds an aura at, as a mask of bits 0 to 2; 0 for
            /// no holder.
            static int64 EffectsOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                int64 mask = 0;
                for (uint32 i = 0; holder && i < MAX_EFFECT_INDEX; ++i)
                {
                    mask |= (holder->GetAuraByEffectIndex(SpellEffectIndex(i)) ? int64(1) : int64(0)) << i;
                }
                return mask;
            }

            /// The effects of a mask of EffectsOf joined by `+`; `none` for none, `?` for a step not read.
            static std::string Effects(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                std::string out;
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        out += (out.empty() ? "" : "+") + U(i);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }
        };

        /**
         * S1316 `warlock-fear`: Fear (5782) cast by a level 85 human warlock with no talents, Precision (13843, by call) and
         * Fear learned, at two hostile level 85 human players (his enemies by free-for-all PvP), A eight yards ahead and
         * eight to one side and B eight yards ahead and eight to the other; the Camel stands ten yards ahead and is not
         * cast at. His mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: Fear at A, a cast of 1.7 s; the step lasts 2.5 s;
         *  2. at 2.8 s: what the cast left on A is read (the effects of its holder, its whole duration, whether A holds a
         *     root, whether Fear is on cooldown for him), then Fear taken off A by call, Glyph of Fear (56244) put on him by
         *     call and Fear at B; the step lasts 2.5 s, the cast's end and the glyph's cooldown in it;
         *  3. at 5.3 s: what the cast left on B is read as for A, and the cooldown packets of the second step are counted,
         *     then Fear at B again, at once; the step lasts 2.5 s;
         *  4. at 7.8 s: nothing done; the step marks the end.
         *
         * `fear`: `fear=eff=<A's holder's effects>/<B's>,whole=<ms, A's>/<B's>,root=<1 when the target holds a root, A>/<B>,
         * cooldown=<1 when Fear is on cooldown for him, after the first cast>/<after the glyphed one>,told=<cooldown packets
         * of the glyphed cast that name Fear and 5000 ms>,again=<refused as NOT_READY, or cast>`. OK when the unglyphed
         * holder holds effects 0 and 1 only (the retail 4.3.4 sniff, build 15595, 2012-05-28, packet 135944: the aura of
         * Fear has two effects), the glyphed one all three, each lasts 8000 ms on a player (the sniff), A holds no root and
         * B holds one, Fear is on no cooldown after the first cast and on one after the glyphed cast, his client is told
         * Fear's 5000 ms once (the glyph's text: "causes Fear to have a $s1 sec cooldown", its first effect 5) and the
         * second glyphed Fear is refused as NOT_READY. The master keeps the root with or without the glyph (effects
         * 0+1+2 both times), starts no cooldown and casts the second Fear: BUG.
         */
        class WarlockFear : public WarlockControlScenario
        {
        public:
            WarlockFear() : WarlockControlScenario("warlock-fear", 1316, "fear") {}

            void Prepare() override
            {
                m_hostileA = ObjectGuid();
                m_hostileB = ObjectGuid();
                WarlockControlScenario::Prepare();
            }

        protected:
            std::vector<uint32> Spells() const override { return { kFear }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kGlyphedMs), Wait(kAgainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 56244: 26 fields, fnv e75946ea
                    { 56244, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
                m_hostileA = StageHostile(p, kSideYards, kSideYards, "first");
                m_hostileB = StageHostile(p, kSideYards, -kSideYards, "second");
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
                if (k == kEnd)
                {
                    return;
                }
                Player* a = sPlayerRegistry.Find(m_hostileA);
                Player* b = sPlayerRegistry.Find(m_hostileB);
                if (!a || !b)
                {
                    m_rec.Note("a hostile player did not spawn");
                    return;
                }
                if (k == kUnglyphed)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFear, a, uint8(k + 1)));
                    m_rec.Note("his Fear at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kGlyphed)
                {
                    ReadFear(reads, p, a, "A");
                    a->RemoveAurasDueToSpell(kFear);
                    reads["ended"] = Holds(a, kFear) ? 0 : 1;
                    PutAura(p, kGlyph);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("Fear taken off A by call: " + std::string(reads["ended"] ? "gone" : "still held") + "; Glyph of Fear (" + U(kGlyph) +
                               ") put on him by call: " + (reads["glyph"] ? "held" : "not held"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFear, b, uint8(k + 1)));
                    m_rec.Note("his Fear at B, glyphed: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadFear(reads, p, b, "B");
                reads["told"] = int64(CooldownsTold(kGlyphed, kFear, kGlyphCooldownMs));
                m_rec.Note("cooldown packets of the glyphed cast naming Fear and " + U(kGlyphCooldownMs) + " ms: " + U(uint32(reads["told"])));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kFear, b, uint8(k + 1)));
                m_rec.Note("his Fear at B again: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kUnglyphed, "cast") == int64(kFear) && Kept(st, kGlyphed, "cast") == int64(kFear) &&
                      Kept(st, kAgain, "cast") == int64(kFear) && Kept(st, kGlyphed, "ended") == 1 && Kept(st, kGlyphed, "glyph") == 1;
                CastPath const again = CastPathOf(kAgain);
                bool const refused = again.failed == kFear && again.result == int32(SPELL_FAILED_NOT_READY) && !again.start;
                bool const cast = again.start == kFear && !again.failed;
                std::string const value = std::string("fear=eff=") + Effects(Kept(st, kGlyphed, "mask")) + "/" + Effects(Kept(st, kAgain, "mask")) +
                                          ",whole=" + std::to_string(Kept(st, kGlyphed, "whole")) + "/" + std::to_string(Kept(st, kAgain, "whole")) +
                                          ",root=" + std::to_string(Kept(st, kGlyphed, "root")) + "/" + std::to_string(Kept(st, kAgain, "root")) +
                                          ",cooldown=" + std::to_string(Kept(st, kGlyphed, "cooldown")) + "/" + std::to_string(Kept(st, kAgain, "cooldown")) +
                                          ",told=" + std::to_string(Kept(st, kAgain, "told")) +
                                          ",again=" + (refused ? "refused NOT_READY" : cast ? "cast" : "neither");
                bool const ok = ran && Kept(st, kGlyphed, "mask") == 3 && Kept(st, kAgain, "mask") == 7 &&
                                Kept(st, kGlyphed, "whole") == kPlayerMs && Kept(st, kAgain, "whole") == kPlayerMs &&
                                Kept(st, kGlyphed, "root") == 0 && Kept(st, kAgain, "root") == 1 &&
                                Kept(st, kGlyphed, "cooldown") == 0 && Kept(st, kAgain, "cooldown") == 1 &&
                                Kept(st, kAgain, "told") == 1 && refused;
                std::string const detail =
                    "Fear (" + U(kFear) + ") holds its fear and its speed increase only (the retail 4.3.4 sniff, packet 135944), 8 s on a player, and keeps "
                    "the root of its third effect with Glyph of Fear (" + U(kGlyph) + "), which gives Fear a 5 s cooldown his client is told, so that a second "
                    "Fear is refused as not ready; the master keeps the root without the glyph, starts no cooldown and casts the second Fear";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kGlyph = 56244;             ///< Glyph of Fear: its first effect holds the 5 s cooldown
            static constexpr uint32 kGlyphCooldownMs = 5000;
            static constexpr int64 kPlayerMs = 8000;            ///< the whole duration of Fear on a player (the retail sniff)
            static constexpr float kSideYards = 8.0f;
            static constexpr uint32 kCastMs = 2500;             ///< Fear's 1.7 s and the time to its read
            static constexpr uint32 kGlyphedMs = 2500;
            static constexpr uint32 kAgainMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kUnglyphed = 0;
            static constexpr uint32 kGlyphed = 1;
            static constexpr uint32 kAgain = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_hostileA;                              ///< the first hostile player
            ObjectGuid m_hostileB;                              ///< the second

            /// What `target` holds of the Fear he cast, kept in `reads`: its holder's effects, its whole duration, whether it
            /// holds a root, and whether Fear is on cooldown for him.
            void ReadFear(std::map<std::string, int64>& reads, Player* p, Player* target, char const* which)
            {
                reads["mask"] = EffectsOf(target, kFear);
                reads["whole"] = HolderDuration(target, kFear);
                reads["root"] = target->HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0;
                reads["cooldown"] = p->HasSpellCooldown(kFear) ? 1 : 0;
                m_rec.Note(std::string("what his Fear left on ") + which + ": effects [" + Effects(reads["mask"]) + "], whole duration " +
                           std::to_string(reads["whole"]) + " ms, " + (reads["root"] ? "a root held" : "no root held") + "; Fear " +
                           (reads["cooldown"] ? "on" : "not on") + " cooldown for him");
            }

            /// The cooldown packets in step k's windows that name `spell` with `ms` milliseconds.
            uint32 CooldownsTold(uint32 k, uint32 spell, uint32 ms) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::string const pair = U(spell) + ":" + U(ms);
                uint32 told = 0;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELL_COOLDOWN);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        std::string text;
                        if (seen[i]->payload.empty() ||
                            !Trace::DecodeSpellCooldown(&seen[i]->payload[0], seen[i]->payload.size(), roles, text))
                        {
                            continue;
                        }
                        size_t const at = text.find(pair);
                        if (at != std::string::npos && at > 0 && (text[at - 1] == '[' || text[at - 1] == ',') &&
                            at + pair.size() < text.size() && (text[at + pair.size()] == ',' || text[at + pair.size()] == ']'))
                        {
                            ++told;
                        }
                    }
                }
                return told;
            }

            /// A level 85 human player `dx` and `dy` yards from the warlock, staged as the other players are, and his
            /// enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p, float dx, float dy, char const* which)
            {
                float const x = P0.x + dx;
                float const y = P0.y + dy;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note(std::string("the ") + which + " hostile player did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the ") + which + " hostile player: level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }
        };

        /**
         * S1317 `warlock-banish-health-funnel`: Banish (710) cast twice at a Felflame Infernal (1) (35262, a demon of
         * level 82 of the world database that runs no AI, which Banish takes: "Only works on Demons and Elementals"), then
         * Health Funnel (755) at his Felhunter, by a level 85 human warlock with no talents, Precision (13843, by call) and
         * his spell crit taken to none by Increased Critical Spell (23434, at -100, by call), so that no tick crits. His
         * mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: Banish at the Infernal, a cast of 1.5 s; the step lasts 2.5 s;
         *  2. at 2.8 s: whether the Infernal holds his Banish is read, then Banish at it again; the step lasts 2.5 s;
         *  3. at 5.3 s: whether the Infernal holds his Banish is read again; then the Felhunter's health is set to half of
         *     its maximum and his own to his maximum, and Health Funnel is cast at the Felhunter, a channel of 3 s with a
         *     tick every second (a channel is cast at the next update, so its ticks are read in the step's windows, and his
         *     health 1.5 s and 2.5 s after the act, after the first and second ticks and before the third, while the funnel's
         *     second effect holds his health regeneration at -100 percent); the step lasts 5.0 s;
         *  4. at 10.3 s: nothing done; the step marks the end.
         *
         * `banish`: `banish=held=<1 when the Infernal held his Banish after the first cast>/<after the second>,whole=<the
         * first holder's whole duration, ms>,funnel=ticks=<his Health Funnel's heal ticks on the Felhunter in step 3>,heal=<each
         * tick's amount joined by +>/<6 percent of its maximum health, the fraction cut off>,paid=<health he lost by 1.5 s>/<by
         * 2.5 s>/<1 percent of his maximum health, the fraction cut off>`. OK when the Infernal held the Banish after the
         * first cast and none after the second (the text: "Casting Banish on a banished target will cancel the spell"), the
         * funnel healed twice or more and every tick is 6 percent of the Felhunter's maximum health (the first effect of the
         * client's data: "restore $s1% of your summoned Demon's total health every $t1 sec"), and he had lost one and then
         * two costs of 1 percent of his maximum health (the third effect: "Sacrifices $s3% of your total health"). The
         * master has the second Banish refresh the first (held after both) and the funnel cost him nothing (paid 0/0): BUG.
         */
        class WarlockBanishHealthFunnel : public WarlockControlScenario
        {
        public:
            WarlockBanishHealthFunnel() : WarlockControlScenario("warlock-banish-health-funnel", 1317, "banish") {}

            void Prepare() override
            {
                m_player = ObjectGuid();
                m_health[0] = -1;
                m_health[1] = -1;
                WarlockControlScenario::Prepare();
                uint32 const act = kFirstAtMs + kBanishMs + kAgainMs;
                At(act + kFirstReadMs, [this]() { ReadHealth(0); });
                At(act + kSecondReadMs, [this]() { ReadHealth(1); });
            }

        protected:
            std::vector<uint32> Spells() const override { return { kBanish, kHealthFunnel }; }
            uint32 PetEntry() const override { return kFelhunterEntry; }
            uint32 TargetEntry() const override { return kInfernal; }
            uint32 TargetLevel() const override { return kInfernalLevel; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBanishMs), Wait(kAgainMs), Wait(kFunnelMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 710: 72 fields, fnv 33b62755
                    { 710, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 755: 72 fields, fnv f2adae12
                    { 755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1074580685 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 88 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_player = p.GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held") +
                           "; his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* infernal) override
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
                if (k == kEnd)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kFirst)
                {
                    reads["cast"] = int64(CastAsHandler(p, kBanish, infernal, uint8(k + 1)));
                    m_rec.Note("his Banish at the Infernal: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kSecond)
                {
                    ReadBanish(reads, p, infernal, "after the first cast");
                    reads["cast"] = int64(CastAsHandler(p, kBanish, infernal, uint8(k + 1)));
                    m_rec.Note("his Banish at the Infernal again: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadBanish(reads, p, infernal, "after the second cast");
                Pet* demon = p->GetPet();
                reads["pet"] = demon ? 1 : 0;
                if (!demon)
                {
                    m_rec.Note("he has no demon");
                    return;
                }
                demon->SetHealth(demon->GetMaxHealth() / 2);
                p->SetHealth(p->GetMaxHealth());
                reads["petMax"] = int64(demon->GetMaxHealth());
                reads["full"] = int64(p->GetMaxHealth());
                reads["cast"] = int64(CastAsHandler(p, kHealthFunnel, demon, uint8(k + 1)));
                m_rec.Note("the Felhunter's health set to half of " + std::to_string(reads["petMax"]) + ", his own to " + std::to_string(reads["full"]) +
                           "; his Health Funnel at the Felhunter: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kFirst, "cast") == int64(kBanish) && Kept(st, kSecond, "cast") == int64(kBanish) &&
                      Kept(st, kFunnel, "cast") == int64(kHealthFunnel) && Kept(st, kFunnel, "pet") == 1;
                int64 const petMax = Kept(st, kFunnel, "petMax");
                int64 const full = Kept(st, kFunnel, "full");
                int64 const heal = petMax > 0 ? petMax * kHealPercent / 100 : 0;
                int64 const cost = full > 0 ? full * kCostPercent / 100 : 0;
                std::vector<uint32> const ticks = TickAmounts(kFunnel, kHealthFunnel);
                bool every = !ticks.empty() && heal > 0;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    every = every && int64(ticks[i]) == heal;
                }
                int64 const paidFirst = m_health[0] >= 0 && full > 0 ? full - m_health[0] : -1;
                int64 const paidSecond = m_health[1] >= 0 && full > 0 ? full - m_health[1] : -1;
                std::string const value = std::string("banish=held=") + std::to_string(Kept(st, kSecond, "held")) + "/" +
                                          std::to_string(Kept(st, kFunnel, "held")) + ",whole=" + std::to_string(Kept(st, kSecond, "whole")) +
                                          ",funnel=ticks=" + U(uint32(ticks.size())) + ",heal=" + Joined(ticks) + "/" + std::to_string(heal) +
                                          ",paid=" + std::to_string(paidFirst) + "/" + std::to_string(paidSecond) + "/" + std::to_string(cost);
                bool const ok = ran && Kept(st, kSecond, "held") == 1 && Kept(st, kFunnel, "held") == 0 && ticks.size() >= 2 && every &&
                                cost > 0 && paidFirst == cost && paidSecond == 2 * cost;
                std::string const detail =
                    "a second Banish (" + U(kBanish) + ") of the warlock's at a target that holds his Banish ends it (the text: \"Casting Banish on a "
                    "banished target will cancel the spell\"), and each tick of Health Funnel (" + U(kHealthFunnel) + ") heals the Felhunter for 6 percent of its "
                    "maximum health and costs him 1 percent of his own; the master has the second Banish refresh the first and the funnel cost him nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBanish = 710;
            static constexpr uint32 kHealthFunnel = 755;
            static constexpr uint32 kInfernal = 35262;          ///< Felflame Infernal (1): a demon at its template's level 82 that runs no AI
            static constexpr uint32 kInfernalLevel = 82;
            static constexpr int64 kHealPercent = 6;            ///< the first effect of Health Funnel: the share of the demon's maximum health a tick heals
            static constexpr int64 kCostPercent = 1;            ///< its third effect: the share of his maximum health a tick costs him
            static constexpr uint32 kBanishMs = 2500;           ///< Banish's 1.5 s and the time to its read
            static constexpr uint32 kAgainMs = 2500;
            static constexpr uint32 kFunnelMs = 5000;           ///< a channel of 3 s, started at the next update, and the time to its ticks
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFirstReadMs = 1500;        ///< after the funnel's act: after its first tick and before its second
            static constexpr uint32 kSecondReadMs = 2500;       ///< after its second tick and before its third
            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kSecond = 1;
            static constexpr uint32 kFunnel = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_player;                                ///< the warlock
            int64 m_health[2];                                  ///< his health at the two reads after the funnel's act; -1 not read

            /// Whether `infernal` holds the Banish `p` cast, kept in `reads`, with the whole duration of the holder.
            void ReadBanish(std::map<std::string, int64>& reads, Player* p, Creature* infernal, char const* when)
            {
                reads["held"] = infernal->GetSpellAuraHolder(kBanish, p->GetObjectGuid()) ? 1 : 0;
                reads["whole"] = HolderDuration(infernal, kBanish);
                m_rec.Note(std::string("the Infernal ") + (reads["held"] ? "holds" : "does not hold") + " his Banish " + when + ", whole duration " +
                           std::to_string(reads["whole"]) + " ms");
            }

            /// His health, read `which` (0 or 1) of the two times after the funnel's act.
            void ReadHealth(uint32 which)
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    return;
                }
                m_health[which] = int64(p->GetHealth());
                m_rec.Note("his health after the funnel's tick " + U(which + 1) + ": " + std::to_string(m_health[which]));
            }
        };

        /**
         * S1318 `warlock-demon-soul`: Demon Soul (77801) cast by a level 85 human warlock with no talents, mana set to
         * its maximum before each cast (the cast handler's, CastAsHandler), first with his Felhunter out and then with an
         * Imp. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Demon Soul at himself; the step lasts 3.0 s;
         *  2. at 3.3 s: which powers he holds and the whole duration of the Felhunter's are read, the Felhunter's power
         *     taken off him by call, the Felhunter ended by call and an Imp built in its place (the demon scaling scenarios'
         *     way), Demon Soul's cooldown taken off him by call (the cooldown store runs on the wall clock, which the
         *     harness does not advance) and Demon Soul cast again; the step lasts 3.0 s;
         *  3. at 6.3 s: which powers he holds and the whole duration of the Imp's are read; the step marks the end.
         *
         * `soul`: `soul=felhunter=<his demon's creature entry>:<the powers he held, joined by +>/<the whole duration of
         * 79460, ms>,imp=<the entry>:<the powers>/<the whole duration of 79459, ms>`; the powers are among 79459 (the Imp's),
         * 79460 (the Felhunter's), 79462 (the Felguard's), 79463 (the Succubus') and 79464 (the Voidwalker's), `none` for none.
         * OK when he held 79460 alone for 20000 ms after the first cast and 79459 alone for 20000 ms after the second (the
         * text: "granting the Warlock a temporary power depending on the demon currently enslaved"; the retail 4.3.4 sniff,
         * build 15595, 2012-05-28: the cast in packet 189058, then 79460 in packet 189110, 20 s in packet 182284). The
         * master casts nothing for the script effect: `none` both times (BUG).
         */
        class WarlockDemonSoul : public WarlockControlScenario
        {
        public:
            WarlockDemonSoul() : WarlockControlScenario("warlock-demon-soul", 1318, "demonsoul") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDemonSoul }; }
            uint32 PetEntry() const override { return kFelhunterEntry; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulMs), Wait(kImpMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 77801: 26 fields, fnv 4811224d
                    { 77801, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79459: 26 fields, fnv 16a36c1f
                    { 79459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 563774587142405 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79460: 26 fields, fnv c1e6e9a5
                    { 79460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1181116023834 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79462: 49 fields, fnv 8142f7a8
                    { 79462, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 563224831328261 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 79463: 26 fields, fnv 31b6f32c
                    { 79463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79464: 49 fields, fnv e032c84f
                    { 79464, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                AppendDemonPrints(prints, DEMON_IMP);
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
                if (k == kFelhunter)
                {
                    CastSoul(reads, p, k);
                    return;
                }
                // what the first cast gave him (at the second step) or the second (at the end) and his demon's entry, read before
                // the demon is changed
                ReadPowers(reads, p, k == kImp ? kFelhunterPower : kImpPower);
                if (k == kImp)
                {
                    p->RemoveAurasDueToSpell(kFelhunterPower);
                    EndDemon(p);
                    if (!BuildOwnedPet(p, kImpEntry, P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI()))
                    {
                        m_rec.Note("his Imp was not built");
                    }
                    p->RemoveSpellCooldown(kDemonSoul, true);
                    m_rec.Note("his Felhunter's power taken off, his Felhunter ended and an Imp built by call; his Demon Soul cooldown taken off by call: " +
                               std::string(p->HasSpellCooldown(kDemonSoul) ? "still held" : "gone"));
                    CastSoul(reads, p, k);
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
                ran = ran && Kept(st, kFelhunter, "cast") == int64(kDemonSoul) && Kept(st, kImp, "cast") == int64(kDemonSoul);
                // the first cast's powers are read at the second step's act, the second cast's at the end's
                int64 const felhunterPowers = Kept(st, kImp, "powers");
                int64 const impPowers = Kept(st, kEnd, "powers");
                std::string const value = std::string("soul=felhunter=") + U(uint32(Kept(st, kImp, "demon"))) + ":" + Powers(felhunterPowers) + "/" +
                                          std::to_string(Kept(st, kImp, "whole")) + ",imp=" + U(uint32(Kept(st, kEnd, "demon"))) + ":" +
                                          Powers(impPowers) + "/" + std::to_string(Kept(st, kEnd, "whole"));
                bool const ok = ran && Kept(st, kImp, "demon") == int64(kFelhunterEntry) && felhunterPowers == kFelhunterBit &&
                                Kept(st, kImp, "whole") == kPowerMs && Kept(st, kEnd, "demon") == int64(kImpEntry) && impPowers == kImpBit &&
                                Kept(st, kEnd, "whole") == kPowerMs;
                std::string const detail =
                    "Demon Soul (" + U(kDemonSoul) + ") gives the power of the demon he has out: " + U(kFelhunterPower) + " with the Felhunter and " + U(kImpPower) +
                    " with the Imp, 20 s each (the retail 4.3.4 sniff, packets 189058, 189110 and 182284); the master gives none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonSoul = 77801;
            static constexpr uint32 kImpPower = 79459;
            static constexpr uint32 kFelhunterPower = 79460;
            static constexpr uint32 kFelguardPower = 79462;
            static constexpr uint32 kSuccubusPower = 79463;
            static constexpr uint32 kVoidwalkerPower = 79464;
            static constexpr int64 kImpBit = 1;                 ///< bit 0 of the powers mask
            static constexpr int64 kFelhunterBit = 2;           ///< bit 1
            static constexpr int64 kPowerMs = 20000;            ///< the whole duration of a power: 20 s
            static constexpr uint32 kSoulMs = 3000;
            static constexpr uint32 kImpMs = 3000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFelhunter = 0;
            static constexpr uint32 kImp = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;

            /// The five powers by their bit in a powers mask: the Imp's, the Felhunter's, the Felguard's, the Succubus' and
            /// the Voidwalker's.
            static uint32 const* PowerIds()
            {
                static uint32 const ids[5] = { kImpPower, kFelhunterPower, kFelguardPower, kSuccubusPower, kVoidwalkerPower };
                return ids;
            }

            /// The powers of a mask joined by `+`; `none` for none, `?` for a step not read.
            static std::string Powers(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                std::string out;
                for (uint32 i = 0; i < 5; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        out += (out.empty() ? "" : "+") + U(PowerIds()[i]);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// Demon Soul cast at himself with his mana at its maximum, the cast kept in `reads`.
            void CastSoul(std::map<std::string, int64>& reads, Player* p, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kDemonSoul, p, uint8(k + 1)));
                Pet* demon = p->GetPet();
                m_rec.Note("his Demon Soul with his demon of creature " + U(demon ? demon->GetEntry() : 0) + " out: cast " + U(uint32(reads["cast"])));
            }

            /// The powers `p` holds as a mask, the creature entry of his demon and the whole duration of `power`, kept in
            /// `reads`.
            void ReadPowers(std::map<std::string, int64>& reads, Player* p, uint32 power)
            {
                int64 mask = 0;
                for (uint32 i = 0; i < 5; ++i)
                {
                    mask |= Holds(p, PowerIds()[i]) << i;
                }
                Pet* demon = p->GetPet();
                reads["powers"] = mask;
                reads["demon"] = demon ? int64(demon->GetEntry()) : 0;
                reads["whole"] = HolderDuration(p, power);
                m_rec.Note("his demon of creature " + std::to_string(reads["demon"]) + "; the powers he holds [" + Powers(mask) + "], whole duration of " +
                           U(power) + " " + std::to_string(reads["whole"]) + " ms");
            }
        };
    }

    void RegisterWarlockControlScenarios(Runner& r)
    {
        r.Register(new WarlockFear());
        r.Register(new WarlockBanishHealthFunnel());
        r.Register(new WarlockDemonSoul());
    }
}
