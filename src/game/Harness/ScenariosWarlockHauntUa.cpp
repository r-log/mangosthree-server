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
#include "spells/SpellScriptHooks.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockHauntUa.cpp
 * @brief The warlock's Haunt and Unstable Affliction scenarios, orders 1325 and 1326: what Haunt's returning soul heals
 * when the target's shields took part of its hit or the hit killed the target, and what a dispelled Unstable
 * Affliction does to the dispeller. Neither file nor scenario names a warlock header or leaf: the numbers a leaf
 * reckons are typed here as local helpers, quoting their source.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110) so that Affliction
         * is his primary tree (which teaches Haunt and Unstable Affliction and brings Shadow Mastery, 87339), Precision
         * (13843, put on him by call, so that no hit can miss) and a crit aura (23434) put on him by call, the reads of
         * the combat logs a step's windows hold, and steps that are waits whose acts are in ReadOwn, so that a step may
         * last as long as its cast or its flight needs. He holds no Fel Armor, which would heal him for part of what he
         * deals, and no Dark Intent.
         */
        class WarlockHauntUaScenario : public StagedWarlockScenario
        {
        public:
            WarlockHauntUaScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kHitInfoCrit = 0x2;         ///< the critical hit's bit of a damage log's hit info

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            /// The points of the crit aura he is given: -100 takes his crit to none, +100 adds a certain crit.
            virtual int32 CritPoints() const = 0;

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = CritPoints();
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) +
                           " by call: " + (p.HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" + U(kShadowMastery) + "): " +
                           (p.HasAura(kShadowMastery) ? "held" : "not held"));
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

            /// Whether `got` is within a point of `want`: the fraction of a hit is cut off along the way.
            static bool Near(uint64 got, uint64 want)
            {
                return got + 1 >= want && got <= want + 1;
            }

            /// The damage logs of `spell` at `target` in step k's windows, in order.
            std::vector<Trace::SpellDamageLog> DamageLogs(uint32 k, uint32 spell, uint64 target) const
            {
                std::vector<Trace::SpellDamageLog> logs;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        Trace::SpellDamageLog log;
                        if (!seen->payload.empty() && Trace::ReadSpellDamageLog(&seen->payload[0], seen->payload.size(), log) &&
                            log.spell == spell && log.target == target)
                        {
                            logs.push_back(log);
                        }
                    }
                }
                return logs;
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order (the heal as cast, before the
            /// overheal is cut: SMSG_SPELLHEALLOG's own field).
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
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
         * S1325 `warlock-haunt-heal`: Haunt (48181) at the Camel ten yards ahead, by a level 85 human warlock with
         * Improved Life Tap, no spell power staged (his intellect still adds some), Precision and no crit (23434 at
         * -100); his mana is set to its maximum and his health to half before each Haunt and each removal, the Haunt's
         * cooldown taken off by call. The Camel holds a Power Word: Shield (17) put on it by call, cast by him, whose
         * effect 0 amount is set by call: the same shield the priest scenarios put on a unit to read an absorb. Haunt's
         * heal is the Camel's cast of 48210 at him, whose log (SMSG_SPELLHEALLOG about him) is read; the hit's own log
         * (SMSG_SPELLNONMELEEDAMAGELOG) names what it dealt and what the shield took. Steps, the first seven waits whose act
         * is named:
         *  1. at 0.3 s: the shield of 500 put on the Camel;                                    the step lasts 1 s;
         *  2. at 1.3 s: Haunt at the Camel, a cast of 1.5 s and a flight of 0.5 s: its hit deals what 500 of it
         *     leaves and the shield takes 500;                                                 the step lasts 6 s;
         *  3. at 7.3 s: the holder's word and the shield read, then Haunt taken off the Camel by call (the plain
         *     removal, AURA_REMOVE_BY_DEFAULT): the Camel casts the heal at him;              the step lasts 2.5 s;
         *  4. at 9.8 s: a shield of 100,000 put on the Camel;                                  the step lasts 1 s;
         *  5. at 10.8 s: Haunt again: the shield takes the whole hit, which deals nothing;     the step lasts 6 s;
         *  6. at 16.8 s: the holder's word read, Haunt taken off by call;                      the step lasts 2.5 s;
         *  7. at 19.3 s: the shield taken off and the Camel's health set to 1% of its maximum, below the hit;
         *                                                                                      the step lasts 1 s;
         *  8. at 20.3 s: Haunt, a killing cast (KillingCast) that must not crit, read kCastReadMs after it: the hit
         *     kills the Camel, whose death takes Haunt off it before the heal can be left in the holder.
         * Each heal is the SMSG_SPELLHEALLOG of 48210 about him in its step's windows, each hit the damage log of 48181
         * at the Camel in its own.
         *
         * `haunt`: `haunt=partial=<heal>/<dealt>+<absorbed>,full=<heal>/<dealt>+<absorbed>,kill=<heal>/<dealt>+<absorbed>`
         * (`none` for a heal that did not come). OK when each step's heals are one heal of what its hit dealt plus
         * what the shield took of it, never the resisted part: the first hit has 500 absorbed and a part dealt, the
         * second is fully absorbed (0 dealt, the whole hit absorbed: retail's 0 dealt and 2,765 absorbed healed 2,765,
         * the retail 4.3.4 sniff, build 15595, 2012-05-28, packets 72214 and 76386), the third kills the Camel and heals
         * its damage once (nothing absorbed). The master stores the part dealt alone (the shield's part is not in it) and
         * so heals 500 less at the first, nothing at the second (a word of 0), and the same at the third: BUG.
         *
         * Judged by the logs, not by a typed number: the heal is the hit's own log fields added. The word the holder
         * keeps and the master's counter in the dummy aura are noted, not judged.
         */
        class WarlockHauntHeal : public WarlockHauntUaScenario
        {
        public:
            WarlockHauntHeal() : WarlockHauntUaScenario("warlock-haunt-heal", 1325, "haunt") {}

        protected:
            int32 CritPoints() const override { return -kCritAuraPoints; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }
            std::vector<uint32> Spells() const override { return { kHaunt }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                Step kill = KillingCast(kHaunt, false);
                kill.clearCooldown = true;
                return { Wait(kShieldMs), Wait(kHauntMs), Wait(kRemoveMs), Wait(kShieldMs), Wait(kHauntMs), Wait(kRemoveMs), Wait(kLowMs), kill };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 48181: 72 fields, fnv 4258b409
                    { 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 48210: 26 fields, fnv 8eea3265
                    { 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17: 26 fields, fnv bff13de9
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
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
                    if (k == kKill)
                    {
                        reads["dead"] = camel->IsAlive() ? 0 : 1;
                        m_rec.Note(std::string("the Camel is ") + (reads["dead"] ? "dead" : "alive") + " at the killing hit's read");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kPutShield || k == kPutBig)
                {
                    int32 const amount = k == kPutShield ? kShieldAmount : kBigAmount;
                    PutReadyAura(camel, kShield, kShieldAuraMs, p);
                    if (Aura* aura = camel->GetAura(kShield, EFFECT_INDEX_0))
                    {
                        aura->GetModifier()->m_amount = amount;
                    }
                    reads["shield"] = ShieldAmount(camel);
                    m_rec.Note("his " + U(kShield) + " put on the Camel by call: " + HolderOf(camel, kShield) + ", absorbing " +
                               std::to_string(reads["shield"]) + " (wanted " + std::to_string(amount) + ")");
                }
                else if (k == kHauntShield || k == kHauntBig)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->SetHealth(p->GetMaxHealth() / 2);
                    p->RemoveSpellCooldown(kHaunt, true);
                    reads["cast"] = int64(CastAsHandler(p, kHaunt, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call, his mana full, his cooldown of " +
                               U(kHaunt) + " taken off; he casts Haunt at the Camel: cast " + U(uint32(reads["cast"])) + "; the Camel's health " +
                               U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + ", its shield " + std::to_string(ShieldAmount(camel)));
                }
                else if (k == kRemoveShield || k == kRemoveBig)
                {
                    SpellAuraHolder* holder = camel->GetSpellAuraHolder(kHaunt, p->GetObjectGuid());
                    Aura* dummy = camel->GetAura(kHaunt, EFFECT_INDEX_1);
                    reads["held"] = holder ? 1 : 0;
                    reads["word"] = holder ? int64(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1)) : -1;
                    reads["counter"] = dummy ? int64(dummy->GetModifier()->m_amount) : -1;
                    reads["shieldLeft"] = ShieldAmount(camel);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    camel->RemoveAurasDueToSpell(kHaunt);
                    reads["gone"] = camel->HasAura(kHaunt) ? 0 : 1;
                    m_rec.Note("the Camel's Haunt before its removal: " + HolderOf(camel, kHaunt) + "; the holder's script word " +
                               std::to_string(reads["word"]) + " and the dummy aura's amount " + std::to_string(reads["counter"]) +
                               " (recorded, not judged), its shield " + std::to_string(reads["shieldLeft"]) + " (-1 for none); his health " +
                               U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; Haunt taken off by call: " +
                               (reads["gone"] ? "gone" : "still on the Camel"));
                }
                else if (k == kLow)
                {
                    reads["shieldHeld"] = camel->HasAura(kShield) ? 1 : 0;
                    camel->RemoveAurasDueToSpell(kShield);
                    camel->SetHealth(camel->GetMaxHealth() / 100);
                    reads["health"] = camel->GetHealth();
                    m_rec.Note(std::string("his shield on the Camel ") + (reads["shieldHeld"] ? "was still held; taken off by call" : "is gone") +
                               "; the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to 1% by call");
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
                uint64 const camel = st.target.GetRawValue();
                ran = ran && Kept(st, kPutShield, "shield") == kShieldAmount && Kept(st, kPutBig, "shield") == kBigAmount &&
                      Kept(st, kHauntShield, "cast") == int64(kHaunt) && Kept(st, kHauntBig, "cast") == int64(kHaunt) &&
                      Kept(st, kRemoveShield, "gone") == 1 && Kept(st, kRemoveBig, "gone") == 1 && Kept(st, kLow, "health") > 0;

                std::vector<Trace::SpellDamageLog> const first = DamageLogs(kHauntShield, kHaunt, camel);
                std::vector<Trace::SpellDamageLog> const second = DamageLogs(kHauntBig, kHaunt, camel);
                std::vector<Trace::SpellDamageLog> const third = DamageLogs(kKill, kHaunt, camel);
                std::vector<uint32> const healFirst = HealAmounts(kRemoveShield, kHauntHeal);
                std::vector<uint32> const healSecond = HealAmounts(kRemoveBig, kHauntHeal);
                std::vector<uint32> const healThird = HealAmounts(kKill, kHauntHeal);
                bool const logged = first.size() == 1 && second.size() == 1 && third.size() == 1;
                uint32 const dealt1 = logged ? first[0].damage : 0;
                uint32 const taken1 = logged ? first[0].absorb : 0;
                uint32 const dealt2 = logged ? second[0].damage : 0;
                uint32 const taken2 = logged ? second[0].absorb : 0;
                uint32 const dealt3 = logged ? third[0].damage : 0;
                uint32 const taken3 = logged ? third[0].absorb : 0;

                // The first hit: the shield took its points and a part was dealt; the heal is the two added, and the shield
                // holds what the hit left of it (or is gone, when the hit took all 500). The second: the shield took the whole
                // hit; the heal is what it took. The third: the Camel's death; the heal is its damage.
                int64 const left = Kept(st, kRemoveShield, "shieldLeft");
                bool const bookkept = left == (taken1 >= uint32(kShieldAmount) ? int64(-1) : int64(kShieldAmount) - int64(taken1));
                bool const partial = logged && healFirst.size() == 1 && dealt1 > 0 && taken1 > 0 && taken1 <= uint32(kShieldAmount) && bookkept &&
                                     healFirst[0] == dealt1 + taken1;
                bool const full = logged && healSecond.size() == 1 && dealt2 == 0 && taken2 > 0 && healSecond[0] == taken2;
                bool const kill = logged && healThird.size() == 1 && dealt3 > 0 && healThird[0] == dealt3 + taken3 && Kept(st, kKill, "dead") == 1;

                bool const ok = ran && partial && full && kill;
                std::string const value = "haunt=partial=" + Joined(healFirst) + "/" + U(dealt1) + "+" + U(taken1) + ",full=" + Joined(healSecond) + "/" +
                                          U(dealt2) + "+" + U(taken2) + ",kill=" + Joined(healThird) + "/" + U(dealt3) + "+" + U(taken3);
                std::string const detail =
                    "Haunt (" + U(kHaunt) + ") heals him through " + U(kHauntHeal) + " for the damage its hit dealt plus what the Camel's shield (" + U(kShield) +
                    ") absorbed of it, at the removal of the aura: a hit with " + U(uint32(kShieldAmount)) + " absorbed heals its dealt part and the " +
                    U(uint32(kShieldAmount)) + " too, a hit the shield took whole heals what it took, and a hit that kills the Camel heals its damage once; "
                    "the 3.3.5 code stores the dealt part alone, so it heals " + U(uint32(kShieldAmount)) + " less at the first, nothing at the second and the "
                    "same at the third";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kHauntHeal = 48210;         ///< the soul's heal, cast by the Camel at him when Haunt ends
            static constexpr uint32 kShield = 17;               ///< Power Word: Shield, an absorb of every school, put on the Camel by call
            static constexpr int32 kShieldAmount = 500;         ///< under every Haunt hit: the first hit is partly absorbed
            static constexpr int32 kBigAmount = 100000;         ///< over every Haunt hit: the second hit is fully absorbed
            static constexpr int32 kShieldAuraMs = 60000;      ///< the shield's duration: past the whole scenario
            static constexpr uint32 kShieldMs = 1000;
            static constexpr uint32 kHauntMs = 6000;
            static constexpr uint32 kRemoveMs = 2500;
            static constexpr uint32 kLowMs = 1000;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kPutShield = 0;
            static constexpr uint32 kHauntShield = 1;
            static constexpr uint32 kRemoveShield = 2;
            static constexpr uint32 kPutBig = 3;
            static constexpr uint32 kHauntBig = 4;
            static constexpr uint32 kRemoveBig = 5;
            static constexpr uint32 kLow = 6;
            static constexpr uint32 kKill = 7;

            /// The effect 0 amount of the Camel's holder of the shield; -1 when it holds none.
            static int64 ShieldAmount(Unit* camel)
            {
                Aura const* aura = camel->GetAura(kShield, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }
        };

        /**
         * S1326 `warlock-ua-backlash`: the backlash of a dispelled Unstable Affliction (30108). A level 85 human warlock
         * with Improved Life Tap, spell power 1000 (his intellect adds some: the number is read), Precision, and a crit
         * aura (23434) at +100 put on him by call, so that the backlash would crit if it could; two level 85 human
         * helpers, A (a warrior) five yards to one side of him and B (a priest) five yards to the other: friends of each
         * other and of him, as 1305 stages them (the backlash is aimed at type 25, which a friendly dispeller is a target
         * of); B holds Absolution (33167, put on him by call), which Dispel Magic (527) asks for to dispel a friendly
         * unit. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his Unstable Affliction put on A by call, with him as its caster (a cast at a friendly unit is
         *     refused): the apply reckons the backlash into the holder's word; his spell power, the periodic effect's
         *     value (Unit::CalculateSpellDamage), Shadow Mastery's percent and the word are read;       the step lasts 1 s;
         *  2. at 1.3 s: B casts Dispel Magic at A, triggered, by call: his own cast, whose script casts the friendly
         *     dispel (97690, two harmful magic effects off, since B is a friend of A); the dispel path it makes
         *     (Unit::RemoveAuraHolderDueToSpellByDispel with B as the dispeller) takes the dot off A, and the backlash
         *     (31117) lands on B: a hit of school damage and a silence of 4 s, which B casts at himself for the
         *     warlock (the hit is the warlock's, and a unit's own cast at himself is not rolled against him, so it
         *     cannot miss); whether the client data keeps 31117 from critting (SPELL_ATTR_EX2_CANT_CRIT) is read from
         *     the spell store;                                                                           the step lasts 3 s;
         *  3. at 4.3 s: nothing done; the step marks the end.
         * The backlash's hit is the damage log of 31117 at B in step 2's windows: what it dealt, what B absorbed and
         * what he resisted, added, since the wanted number is the whole hit.
         *
         * `uabacklash`: `backlash=ua=<A holds the dot after step 1>/<after the dispel>,word=<the holder's word>/<wanted>,
         * dealt=<the hit>/<wanted>,crit=<yes/no/none>/<31117 cannot crit>,silence=<B's holder ms>/<B silenced>`. The wanted word is what the
         * client's text and the 4.1.0 notes give: twice nine times the periodic effect's value (223 at level 85: the
         * scaling row's 0.232 times the class's value) plus nine times 0.2 of his spell power (the coefficient of the
         * periodic effect's second row), the fraction cut off; the wanted hit is that times Shadow Mastery's 1.30, which
         * a cast for him takes once and which the spell, with no coefficient of its own (the client's data and the world
         * database hold none), adds no spell power to. OK at `ua=1/0`, the word and the hit as wanted (the hit within a
         * point), no crit although his crit aura is at +100 (31117 "can no longer be critical": the client data's
         * SPELL_ATTR_EX2_CANT_CRIT, read and judged), and the silence of
         * 4,000 ms on B. The master's case reads the first effect of the dot, a script effect of 0, times 9, so the
         * word is 0 and the backlash deals nothing: BUG.
         */
        class WarlockUaBacklash : public WarlockHauntUaScenario
        {
        public:
            WarlockUaBacklash() : WarlockHauntUaScenario("warlock-ua-backlash", 1326, "uabacklash") {}

        protected:
            int32 CritPoints() const override { return kCritAuraPoints; }
            int32 SpellPower() const override { return kSpellPower; }

            /// A and B stand on his two sides, each a level 85 human with his stats initialised, as 1305 stages them.
            void AfterStage(Player& p) override
            {
                WarlockHauntUaScenario::AfterStage(p);
                m_a = ObjectGuid();
                m_b = ObjectGuid();
                Helper(m_a, P0.y + kSideYards, CLASS_WARRIOR);
                Helper(m_b, P0.y - kSideYards, CLASS_PRIEST);
                if (Player* b = sPlayerRegistry.Find(m_b))
                {
                    PutAura(b, kAbsolution);
                    m_rec.Note("B holds Absolution (" + U(kAbsolution) + "), put on him by call: " + (b->HasAura(kAbsolution) ? "yes" : "no"));
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kPutMs), Wait(kDispelMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 31117: 49 fields, fnv 7e1ce818
                    { 31117, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 527: 49 fields, fnv c8f9770e
                    { 527, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 97690: 26 fields, fnv 9dbcd9cd
                    { 97690, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33167: 26 fields, fnv 9b28f6f6
                    { 33167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 554050781184 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Player* a = sPlayerRegistry.Find(m_a);
                Player* b = sPlayerRegistry.Find(m_b);
                if (k == kPut)
                {
                    if (!a)
                    {
                        m_rec.Note("helper A did not spawn");
                        return;
                    }
                    SpellEntry const* info = sSpellStore.LookupEntry(kUnstableAffliction);
                    reads["base"] = info ? int64(p->CalculateSpellDamage(a, info, EFFECT_INDEX_1)) : -1;
                    reads["sp"] = int64(p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                    Aura* mastery = p->GetAura(kShadowMastery, EFFECT_INDEX_0);
                    reads["mastery"] = mastery ? int64(mastery->GetModifier()->m_amount) : 0;
                    PutAura(a, kUnstableAffliction, p);
                    SpellAuraHolder* holder = a->GetSpellAuraHolder(kUnstableAffliction);
                    reads["held"] = holder ? 1 : 0;
                    reads["word"] = holder ? int64(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1)) : -1;
                    m_rec.Note("his " + U(kUnstableAffliction) + " put on A by call (a cast at a friend is refused): A " + (reads["held"] ? "holds it" : "does not hold it") +
                               "; the periodic effect's value " + std::to_string(reads["base"]) + ", his Shadow spell power " + std::to_string(reads["sp"]) +
                               ", Shadow Mastery " + std::to_string(reads["mastery"]) + "%, the holder's script word " + std::to_string(reads["word"]));
                }
                else if (k == kDispel)
                {
                    if (!a || !b)
                    {
                        m_rec.Note("a helper did not spawn");
                        return;
                    }
                    uint32 const healthBefore = b->GetHealth();
                    b->CastSpell(a, kDispelMagic, true);
                    SpellEntry const* backlash = sSpellStore.LookupEntry(kBacklash);
                    reads["cantCrit"] = backlash && backlash->HasAttribute(SPELL_ATTR_EX2_CANT_CRIT) ? 1 : 0;
                    SpellAuraHolder const* silence = b->GetSpellAuraHolder(kBacklash);
                    reads["gone"] = a->GetSpellAuraHolder(kUnstableAffliction) ? 0 : 1;
                    reads["silenceHeld"] = silence ? 1 : 0;
                    reads["positive"] = silence && silence->IsPositive() ? 1 : 0;
                    reads["ms"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
                    reads["silenced"] = b->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SILENCED) ? 1 : 0;
                    reads["healthLost"] = int64(healthBefore) - int64(b->GetHealth());
                    m_rec.Note(std::string("B casts ") + U(kDispelMagic) + " at A, triggered: the dot is " +
                               (reads["gone"] ? "off A" : "still on A") + "; B's " + U(kBacklash) + " " + (silence ? "held" : "none") + ", " +
                               (reads["positive"] ? "positive" : "negative") + ", " + (reads["silenced"] ? "he is silenced" : "he is not silenced") +
                               "; B's health " + U(healthBefore) + " before and " + U(b->GetHealth()) + " after");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const held = Kept(st, kPut, "held");
                int64 const gone = Kept(st, kDispel, "gone");
                int64 const base = Kept(st, kPut, "base");
                int64 const sp = Kept(st, kPut, "sp");
                int64 const mastery = Kept(st, kPut, "mastery");
                int64 const word = Kept(st, kPut, "word");
                int64 const silenceHeld = Kept(st, kDispel, "silenceHeld");
                int64 const positive = Kept(st, kDispel, "positive");
                int64 const ms = Kept(st, kDispel, "ms");
                int64 const silenced = Kept(st, kDispel, "silenced");
                int64 const cantCrit = Kept(st, kDispel, "cantCrit");

                // The wanted word and hit, from the numbers read at step 1.
                uint32 const wantedWord = base >= 0 && sp >= 0 ? BacklashWord(base, sp) : 0;
                uint32 const wanted = mastery > 0 ? uint32(float(wantedWord) * (1.0f + float(mastery) / 100.0f)) : 0;
                std::vector<Trace::SpellDamageLog> const logs = DamageLogs(kDispel, kBacklash, m_b.GetRawValue());
                bool const logged = logs.size() == 1;
                uint64 const hit = logged ? uint64(logs[0].damage) + logs[0].absorb + logs[0].resist : 0;
                bool const crit = logged && (logs[0].hitInfo & kHitInfoCrit) != 0;

                bool const ok = Kept(st, kPut, "ran") == 1 && Kept(st, kDispel, "ran") == 1 && held == 1 && gone == 1 && base == kBase &&
                                mastery == kMasteryPercent && wantedWord > 0 && word == int64(wantedWord) && logged && Near(hit, wanted) && !crit &&
                                cantCrit == 1 && silenceHeld == 1 && positive == 0 && ms == kSilenceMs && silenced == 1;
                std::string const value = "backlash=ua=" + std::to_string(held) + "/" + std::to_string(gone ? 0 : 1) + ",word=" + std::to_string(word) + "/" +
                                          U(wantedWord) + ",dealt=" + (logged ? U(hit) : std::string("none")) + "/" + U(wanted) + ",crit=" +
                                          (logged ? (crit ? "yes" : "no") : "none") + "/" + std::to_string(cantCrit) + ",silence=" + std::to_string(ms) + "/" + std::to_string(silenced);
                std::string const detail =
                    "Unstable Affliction (" + U(kUnstableAffliction) + ") on A, B's Dispel Magic (" + U(kDispelMagic) + ") takes it off and B casts the "
                    "backlash (" + U(kBacklash) + ") at himself for the warlock, never rolled against him: twice nine times the periodic effect's " + U(uint32(kBase)) + " plus nine times 0.2 of "
                    "his Shadow spell power, " + U(wantedWord) + ", times Shadow Mastery's " + std::to_string(mastery) + "% once, " + U(wanted) +
                    " within a point, never a crit although his crit aura is at +100 (the client data's CANT_CRIT), and the silence of " + U(uint32(kSilenceMs)) + " ms; the 3.3.5 case reads the "
                    "script effect of 0 times 9, so the word is 0 and the backlash deals nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kBacklash = 31117;          ///< school damage (type 25) and a 4 s silence (27, type 25)
            static constexpr uint32 kDispelMagic = 527;
            static constexpr uint32 kAbsolution = 33167;        ///< what Dispel Magic asks for to dispel a friendly unit
            static constexpr int32 kSpellPower = 1000;
            static constexpr int64 kBase = 223;                 ///< the periodic effect's value at level 85: 0.232 x 962.33563 (gtSpellScaling, class 9)
            static constexpr int64 kMasteryPercent = 30;        ///< Shadow Mastery's effect 0
            static constexpr int64 kSilenceMs = 4000;          ///< the backlash's second effect keeps its own duration
            static constexpr uint32 kHelperLevel = 85;
            static constexpr float kSideYards = 5.0f;
            static constexpr uint32 kPutMs = 1000;
            static constexpr uint32 kDispelMs = 3000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kPut = 0;
            static constexpr uint32 kDispel = 1;

            /// The whole backlash before Shadow Mastery, as the client's text and the 4.1.0 notes give it: twice ("the
            /// backlash damage is doubled") nine ("$*9;s2") times the periodic effect's value `base`, plus nine times
            /// 0.2 (the coefficient of the periodic effect's second row) of his Shadow spell power `sp`, the fraction cut off.
            static uint32 BacklashWord(int64 base, int64 sp)
            {
                return uint32(2 * 9 * base + 9 * 20 * sp / 100);
            }

            /// A level 85 human of `classId` at `y`, his guid kept in `guid`; the guid stays empty when he did not spawn.
            void Helper(ObjectGuid& guid, float y, uint8 classId)
            {
                if (Player* helper = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), classId))
                {
                    guid = helper->GetObjectGuid();
                    helper->SetLevel(kHelperLevel);
                    helper->InitStatsForLevel(true);
                }
            }

            ObjectGuid m_a;
            ObjectGuid m_b;
        };
    }

    void RegisterWarlockHauntUaScenarios(Runner& r)
    {
        r.Register(new WarlockHauntHeal());
        r.Register(new WarlockUaBacklash());
    }
}
