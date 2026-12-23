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
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanNukeKit.cpp
 * @brief The nuke kit (1743): Lightning Bolt, Chain Lightning, Lava Burst, Flame Shock, Earth Shock, Frost Shock with their shared
 * cooldown, Primal Strike, Lightning Shield's orb and Frostbrand Weapon, each judged by its hit logs against the band the engine
 * reckons for the client's scaled effect, its cost and its casting time.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the nuke kit casts and what it triggers, as prints.py writes them from the client data:
        /// Lightning Bolt (403), Chain Lightning (421), Lava Burst (51505), Flame Shock (8050), Earth Shock (8042), Frost Shock
        /// (8056), Lightning Shield (324) with the orb it casts (26364), Frostbrand Weapon (8033) with the attack its enchantment
        /// procs (8034), Primal Strike (73899) and Hit Me (100446).
        std::vector<SpellPrint> const& NukeKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8056: 49 fields, fnv a2b6460a
                { 8056, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 88 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 7 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8033: 26 fields, fnv 8b4a4af2
                { 8033, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8034: 72 fields, fnv 501b7afb
                { 8034, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 42 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1074161254 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectSpellClassMask.Flags", 71136444419 }, { "eff2.EffectSpellClassMask.Flags2", 4 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 73899: 26 fields, fnv 2194ba6e
                { 73899, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1743 `shaman-nuke-kit`: the plain stage (no talents) at 3000 spell power with his spell crit taken to none by the crit
         * aura at -100, and a Camel 3 yards ahead (inside Primal Strike's 5 and his weapon's reach) with Hit Me (100446) so that no
         * spell or swing of his misses it. Twenty-two steps, each acting at its start, every cast made as the cast handler makes
         * it (his client's cast) with his mana full and the cast's cooldown taken off him by call, and read in the logs of its
         * step's windows:
         *  0. the stage (1.5 s);
         *  1. Lightning Bolt (2.5 s cast); 2. Chain Lightning (2.0 s cast); 3. Flame Shock (instant; its ticks land over steps 3 to
         *     5: 3000 ms apart for 18 000 ms); 4. Lava Burst on the Flame Shocked Camel (2.0 s cast); 5. a wait for the last
         *     ticks (13 s);
         *  6. Earth Shock; 7. Frost Shock with no cooldown taken off him: refused, the shock category shared (19, 6000 ms);
         *  8. Frost Shock with its cooldown taken off him by call: lands;
         *  9-11. three Primal Strikes (a melee ability rolls dodge and parry: the kit judges the hits that landed);
         *  12. Lightning Shield (324) put on him; 13-18. six swings of the Camel at him, 3.2 s apart (the orb has a 3 s cooldown of
         *     its own; a swing can miss, so the kit judges the orbs that came);
         *  19. Frostbrand Weapon put on his main-hand weapon (Unit imbue); 20. forty swings of his at the Camel in one act (the
         *     weapon enchant's chance is 9 procs a minute at the weapon's 1.9 s: 28.5 percent a swing, so no proc in forty swings
         *     is 1.5 in a million); 21. the end.
         * He and the Camel are put in combat with each other in the stage step: the first hit would put them there anyway, and
         * the cost reads (the mana a cast took, taken past the regeneration of his combat state) compare the state before the
         * cast with the state at the next act, so the first cast must not change it.
         * Every amount is read from the engine's own reckoning of the client's scaled effect (ScaledEndsOf at his level, his
         * modifiers, then UnitCombat::SpellDamageBonusDone on the Camel: his spell power term, his percents, the truncation), read in
         * the act before the cast, as its low and high ends; a plain hit is in its band within 3 points and a third of a percent,
         * and the amount is what the log carried before absorb and resist. A cost is the engine's own Spell::CalculatePowerCost
         * against the client's rule (the percent of his base mana) to a point, and the mana the cast took (read by the next act as
         * a fall of mana, through the regeneration it can name, as 1738 reads it). A casting time is the SpellScaling cast time at
         * his level as SMSG_SPELL_START tells it.
         *
         * Ten keys (OK when every one holds):
         *  bolt: Lightning Bolt (12 + die 3 scaled, 0.714 of his nature spell power; 6 percent; 2500 ms): one plain log in the band;
         *  chain: Chain Lightning (0.571; 26 percent; 2000 ms): the primary target's log in its band (the jumps are printed, not
         *    judged: the Camel is alone);
         *  burst: Lava Burst (0.628; 10 percent; 2000 ms) on a Camel that holds his Flame Shock: one log, a crit, in the plain band
         *    with the half of it a crit adds (his client's base: a spell crit deals 150 percent; Elemental Fury, which the plain stage
         *    lacks, takes it to 200);
         *  flame: Flame Shock (0.214; 17 percent): the direct log in its band, six ticks in the tick band (0.1), the aura of 18 000 ms
         *    with a period of 3000 ms;
         *  earth: Earth Shock (0.386; 18 percent): the log in its band;
         *  frost: Frost Shock (0.386; 18 percent): the log in its band, the Camel's run speed at half its rate before and the aura of
         *    8000 ms held;
         *  shocks: the shock category shared: the Frost Shock after the Earth Shock is refused as NOT_READY with his cooldown of it
         *    running and no log of it;
         *  strike: Primal Strike (8 percent): a hit landed in the weapon's band (weapon damage and the scaled bonus, through the
         *    Camel's armor; a crit twice it);
         *  orb: Lightning Shield's orb (26364, 0.267 of his nature spell power): at least one orb in six swings, each in its band,
         *    the charges left three less the orbs;
         *  brand: Frostbrand's attack (8034, effect 1, 0.1 of his frost spell power): at least one proc in forty swings, each in its
         *    band, the Camel slowed to half its run speed for 8000 ms.
         *
         * `nukeKit`: `nukeKit=<ok|off>,keys=<n>/10,off=<the keys that failed, joined by +, or ->`. OK at `nukeKit=ok,keys=10/10,off=-`
         * on both trees (nothing of it is changed by the wave); a key off on the master names a defect.
         */
        class ShamanNukeKit : public ShamanProofScenario
        {
        public:
            ShamanNukeKit() : ShamanProofScenario("shaman-nuke-kit", 1743, "nukeKit") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kLightningBolt, kChainLightning, kLavaBurst, kFlameShock, kEarthShock, kFrostShock, kLightningShield, kFrostbrand, kPrimalStrike };
            }

            /// The Camel swings at him (the orb's proc).
            bool TakesDamage() const override { return true; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), NukeKitPrints().begin(), NukeKitPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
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
                    ReadAfterAct(k, reads, *p, *camel);
                    return;
                }
                reads["ran"] = 1;
                if (k > kStageStep)
                {
                    // the mana the cast before took, read before it is made full again
                    reads["deficit"] = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
                    reads["tickRead"] = RegenTickOf(*p);
                    reads["combatRead"] = p->IsInCombat() ? 1 : 0;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                camel->SetHealth(camel->GetMaxHealth());
                switch (k)
                {
                    case kStageStep:
                        // in combat with each other from the start, so that every cost read shares one combat state (the first hit would
                        // otherwise change his regeneration between the cast and the read)
                        camel->Combat().AddThreat(p);
                        camel->Combat().SetInCombatWith(p);
                        p->Combat().SetInCombatWith(camel);
                        ReadTheStage(*p, *camel, reads);
                        break;
                    case kBoltStep:
                        CastAct(*p, *camel, k, kLightningBolt, true, reads);
                        break;
                    case kChainStep:
                        CastAct(*p, *camel, k, kChainLightning, true, reads);
                        break;
                    case kFlameStep:
                        CastAct(*p, *camel, k, kFlameShock, true, reads);
                        {
                            DamageBand const tick = DamageBandOf(*p, *camel, kFlameShock, EFFECT_INDEX_1, DOT);
                            reads["tlo"] = tick.known ? tick.low : 0;
                            reads["thi"] = tick.known ? tick.high : 0;
                            m_rec.Note("the tick's band " + std::to_string(reads["tlo"]) + " to " + std::to_string(reads["thi"]) + " (scaled base " + std::to_string(tick.points) + ")");
                        }
                        break;
                    case kBurstStep:
                        reads["flameHeld"] = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 1 : 0;
                        CastAct(*p, *camel, k, kLavaBurst, true, reads);
                        break;
                    case kEarthStep:
                        ClearShocks(*p);
                        CastAct(*p, *camel, k, kEarthShock, false, reads);
                        break;
                    case kRefusedStep:
                        // no cooldown taken off him: the Earth Shock's category holds the Frost Shock
                        reads["cooling"] = p->HasSpellCooldown(kFrostShock) ? 1 : 0;
                        CastAct(*p, *camel, k, kFrostShock, false, reads);
                        break;
                    case kFrostStep:
                        ClearShocks(*p);
                        reads["rateBefore"] = int64(std::lround(camel->GetSpeedRate(MOVE_RUN) * 1000000.0f));
                        CastAct(*p, *camel, k, kFrostShock, false, reads);
                        break;
                    case kShieldStep:
                        p->Casting().RemoveSpellCooldown(kLightningShield, true);
                    {
                        DamageBand const orb = DamageBandOf(*p, *camel, kShieldOrb, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                        reads["lo"] = orb.known ? orb.low : 0;
                        reads["hi"] = orb.known ? orb.high : 0;
                        p->CastSpell(p, kLightningShield, true);
                        m_rec.Note("Lightning Shield cast at himself, triggered; the orb's band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " (scaled base " +
                                   std::to_string(orb.points) + ")");
                        break;
                    }
                    case kImbueStep:
                    {
                        Item* weapon = MainHandWeapon(*p);
                        reads["imbued"] = weapon && Imbue(*p, weapon, kFrostbrand) ? 1 : 0;
                        m_rec.Note(std::string("Frostbrand Weapon put on his main-hand weapon: ") + (reads["imbued"] ? "cast" : "not cast"));
                        break;
                    }
                    case kBrandStep:
                        BrandSwings(*p, *camel, reads);
                        break;
                    default:
                        if (k >= kStrikeFirst && k < kStrikeFirst + kStrikes)
                        {
                            StrikeAct(*p, *camel, k, reads);
                        }
                        else if (k >= kSwingFirst && k < kSwingFirst + kSwings)
                        {
                            p->SetHealth(p->GetMaxHealth());
                            camel->Combat().AttackerStateUpdate(p);
                            m_rec.Note("the Camel swings at him");
                        }
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or his spell power, the weapon or the Camel's Hit Me were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("bolt", PlainCast(st, kBoltStep, kLightningBolt, "bolt", detail)));
                keys.push_back(std::make_pair("chain", PlainCast(st, kChainStep, kChainLightning, "chain", detail)));
                keys.push_back(std::make_pair("burst", BurstKey(st, detail)));
                keys.push_back(std::make_pair("flame", FlameKey(st, detail)));
                keys.push_back(std::make_pair("earth", PlainCast(st, kEarthStep, kEarthShock, "earth", detail)));
                keys.push_back(std::make_pair("frost", FrostKey(st, detail)));
                keys.push_back(std::make_pair("shocks", ShocksKey(st, detail)));
                keys.push_back(std::make_pair("strike", StrikeKey(st, detail)));
                keys.push_back(std::make_pair("orb", OrbKey(st, detail)));
                keys.push_back(std::make_pair("brand", BrandKey(st, detail)));
                return KitLine("nukeKit", keys, detail);
            }

        private:
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kChainLightning = 421;
            static constexpr uint32 kLavaBurst = 51505;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFrostShock = 8056;
            static constexpr uint32 kLightningShield = 324;
            static constexpr uint32 kShieldOrb = 26364;
            static constexpr uint32 kFrostbrand = 8033;
            static constexpr uint32 kFrostbrandAttack = 8034;
            static constexpr uint32 kPrimalStrike = 73899;
            static constexpr uint32 kHitMe = 100446;
            static constexpr float kCamelYards = 3.0f;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kBoltStep = 1;
            static constexpr uint32 kChainStep = 2;
            static constexpr uint32 kFlameStep = 3;
            static constexpr uint32 kBurstStep = 4;
            static constexpr uint32 kTicksStep = 5;
            static constexpr uint32 kEarthStep = 6;
            static constexpr uint32 kRefusedStep = 7;
            static constexpr uint32 kFrostStep = 8;
            static constexpr uint32 kStrikeFirst = 9;
            static constexpr uint32 kStrikes = 3;
            static constexpr uint32 kShieldStep = 12;
            static constexpr uint32 kSwingFirst = 13;
            static constexpr uint32 kSwings = 6;
            static constexpr uint32 kImbueStep = 19;
            static constexpr uint32 kBrandStep = 20;
            static constexpr uint32 kSteps = 22;
            static constexpr uint32 kBrandSwings = 40;
            /// How long each step lasts: room for the cast's time and its margin, for Flame Shock's 18 s of ticks (steps 3 to 5 run
            /// 19.3 s), for the orb's 3 s cooldown between swings and for Frostbrand's slow.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 3200, 2800, 3300, 3000, 13000, 2500, 2500, 2500, 2500, 2500, 2500,
                                                        1500, 3200, 3200, 3200, 3200, 3200, 3200, 1500, 5000, 1000 };

            /// 1 when the shield's holder stands and its charges; 0 for none.
            static int64 ShieldCharges(Unit* unit)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(kLightningShield) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// The cooldowns of the three shocks, which share a category, taken off him by call.
            static void ClearShocks(Player& p)
            {
                p.Casting().RemoveSpellCooldown(kEarthShock, true);
                p.Casting().RemoveSpellCooldown(kFrostShock, true);
                p.Casting().RemoveSpellCooldown(kFlameShock, true);
            }

            /// What the stage holds: his spell power in the three schools, the base mana, his main-hand weapon, the Camel's Hit Me, the
            /// crit aura at -100.
            void ReadTheStage(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["nature"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE));
                reads["fire"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                reads["frost"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST));
                reads["baseMana"] = int64(p.GetCreateMana());
                reads["weapon"] = MainHandWeapon(p) ? 1 : 0;
                reads["hitMe"] = Holds(&camel, kHitMe);
                reads["crit"] = Holds(&p, kCritAura);
                reads["ok"] = reads["nature"] >= kSpellPower * 9 / 10 && reads["fire"] >= kSpellPower * 9 / 10 && reads["frost"] >= kSpellPower * 9 / 10 &&
                              reads["baseMana"] > 0 && reads["weapon"] == 1 && reads["hitMe"] == 1 && reads["crit"] == 1 ? 1 : 0;
                m_rec.Note("his spell power nature " + std::to_string(reads["nature"]) + ", fire " + std::to_string(reads["fire"]) + ", frost " + std::to_string(reads["frost"]) +
                           "; base mana " + std::to_string(reads["baseMana"]) + "; main-hand weapon " + (reads["weapon"] ? "held" : "none") + "; the Camel's Hit Me " +
                           (reads["hitMe"] ? "held" : "not held") + "; the crit aura " + (reads["crit"] ? "held" : "not held"));
            }

            /// Keeps what a cast of `spell` needs judged (the band of its effect 0 or 1, the cost both ways, the casting time, his regeneration
            /// state) and makes the cast as the cast handler does, his mana full and `clear` taking its cooldown off him first.
            void CastAct(Player& p, Creature& camel, uint32 k, uint32 spell, bool clear, std::map<std::string, int64>& reads)
            {
                if (clear)
                {
                    p.Casting().RemoveSpellCooldown(spell, true);
                }
                SpellEffectIndex const eff = (spell == kEarthShock || spell == kFrostShock) ? EFFECT_INDEX_1 : EFFECT_INDEX_0;
                DamageBand const band = DamageBandOf(p, camel, spell, eff, SPELL_DIRECT_DAMAGE);
                reads["lo"] = band.known ? band.low : 0;
                reads["hi"] = band.known ? band.high : 0;
                reads["tickCast"] = RegenTickOf(p);
                reads["combatCast"] = p.IsInCombat() ? 1 : 0;
                reads["costEngine"] = CostEngineOf(p, spell);
                reads["costRule"] = CostRuleOf(p, spell);
                reads["castWant"] = CastTimeOf(p, spell);
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                m_rec.Note(U(spell) + " cast as the handler makes it: cast " + std::to_string(reads["cast"]) + "; the band " + std::to_string(reads["lo"]) + " to " +
                           std::to_string(reads["hi"]) + " (scaled base " + std::to_string(band.points) + ", spread " + std::to_string(band.spread) + "); the cost " +
                           std::to_string(reads["costEngine"]) + " (the client's rule " + std::to_string(reads["costRule"]) + "), the casting time to come " +
                           std::to_string(reads["castWant"]));
            }

            /// One Primal Strike: the weapon's band kept (the weapon's damage fields, the spell's scaled bonus and his attack power share,
            /// through the Camel's armor), then the cast.
            void StrikeAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(kPrimalStrike, true);
                SpellEntry const* info = sSpellStore.LookupEntry(kPrimalStrike);
                int64 fixed = 0;
                int64 share = 0;
                if (info)
                {
                    fixed = int64(p.Combat().CalculateSpellDamage(&camel, info, EFFECT_INDEX_0));
                    share = int64(p.Combat().SpellBonusWithCoeffs(info, 0, 0, 0, SPELL_DIRECT_DAMAGE, true, SPELL_BONUS_KIND_DAMAGE));
                }
                float const total = p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT);
                int64 const bonus = int64(float(fixed + share) * total);
                int64 const minDamage = int64(p.GetFloatValue(UNIT_FIELD_MINDAMAGE));
                int64 const maxDamage = int64(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE));
                reads["rawLo"] = bonus + minDamage;
                reads["rawHi"] = bonus + maxDamage;
                reads["lo"] = int64(p.Combat().CalcArmorReducedDamage(&camel, uint32(std::max<int64>(reads["rawLo"], 0))));
                reads["hi"] = int64(p.Combat().CalcArmorReducedDamage(&camel, uint32(std::max<int64>(reads["rawHi"], 0))));
                reads["tickCast"] = RegenTickOf(p);
                reads["combatCast"] = p.IsInCombat() ? 1 : 0;
                reads["costEngine"] = CostEngineOf(p, kPrimalStrike);
                reads["costRule"] = CostRuleOf(p, kPrimalStrike);
                reads["cast"] = int64(CastAsHandler(&p, kPrimalStrike, &camel, uint8(k + 1)));
                m_rec.Note("Primal Strike cast: cast " + std::to_string(reads["cast"]) + "; the weapon's damage " + std::to_string(minDamage) + " to " + std::to_string(maxDamage) +
                           ", the scaled bonus " + std::to_string(fixed) + " and his attack power share " + std::to_string(share) + " through " +
                           std::to_string(int64(std::lround(total * 1000.0f))) + " thousandths: " + std::to_string(reads["rawLo"]) + " to " + std::to_string(reads["rawHi"]) +
                           ", through the Camel's armor " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + "; the cost " + std::to_string(reads["costEngine"]));
            }

            /// Frostbrand's band kept, then forty swings of his at the Camel in the act.
            void BrandSwings(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                DamageBand const band = DamageBandOf(p, camel, kFrostbrandAttack, EFFECT_INDEX_1, SPELL_DIRECT_DAMAGE);
                reads["lo"] = band.known ? band.low : 0;
                reads["hi"] = band.known ? band.high : 0;
                reads["rateBefore"] = int64(std::lround(camel.GetSpeedRate(MOVE_RUN) * 1000000.0f));
                Item* weapon = MainHandWeapon(p);
                reads["enchant"] = TemporaryEnchantOf(weapon);
                m_rec.Note("Frostbrand's band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " (scaled base " + std::to_string(band.points) + ", his frost spell power " +
                           std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST)) + "); the weapon's temporary enchantment " + std::to_string(reads["enchant"]));
                for (uint32 swing = 0; swing < kBrandSwings; ++swing)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    p.Combat().AttackerStateUpdate(&camel);
                }
                m_rec.Note(U(kBrandSwings) + " swings of his at the Camel");
            }

            /// What a step left, read 0.3 s into it: Flame Shock's holder, the Camel's slow, the shield's charges, the enchantment.
            void ReadAfterAct(uint32 k, std::map<std::string, int64>& reads, Player& p, Creature& camel)
            {
                reads["read"] = 1;
                if (k == kFlameStep)
                {
                    SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kFlameShock, p.GetObjectGuid());
                    Aura const* aura = camel.Auras().GetAura(kFlameShock, EFFECT_INDEX_1);
                    reads["fsHolder"] = holder ? 1 : 0;
                    reads["fsDuration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    reads["fsPeriod"] = aura ? int64(aura->GetModifier()->periodictime) : -1;
                }
                if (k == kFrostStep || k == kBrandStep)
                {
                    SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(k == kFrostStep ? kFrostShock : kFrostbrandAttack, p.GetObjectGuid());
                    reads["slowHolds"] = holder ? 1 : 0;
                    reads["slowMax"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    reads["slowRate"] = int64(std::lround(camel.GetSpeedRate(MOVE_RUN) * 1000000.0f));
                }
                if (k >= kSwingFirst && k < kSwingFirst + kSwings)
                {
                    reads["charges"] = ShieldCharges(&p);
                }
                if (k == kImbueStep)
                {
                    reads["enchant"] = TemporaryEnchantOf(MainHandWeapon(p));
                }
            }

            /// The mana a cast of step k took: the fall the next act read, taken past the regeneration it can name (0 to 2 ticks of
            /// Player::Regenerate), equal to the engine's cost within 2 points, and the engine's cost within a point of the client's rule.
            bool CostOk(St const& st, uint32 k, std::string& costText) const
            {
                int64 const engine = Kept(st, k, "costEngine");
                int64 const rule = Kept(st, k, "costRule");
                int64 const fall = Kept(st, k + 1, "deficit");
                int64 const tick = Kept(st, k, "tickCast");
                int64 n = -1;
                for (int64 i = 0; i <= 2 && n < 0; ++i)
                {
                    if (std::llabs(fall + i * tick - engine) <= 2)
                    {
                        n = i;
                    }
                }
                bool const sameState = Kept(st, k, "combatCast") == Kept(st, k + 1, "combatRead") && tick == Kept(st, k + 1, "tickRead");
                costText = "cost " + std::to_string(engine) + " (the rule " + std::to_string(rule) + "), fall " + std::to_string(fall) + " with " + std::to_string(n) + " ticks of " + std::to_string(tick);
                return engine > 0 && rule > 0 && std::llabs(engine - rule) <= 1 && fall >= 0 && n >= 0 && sameState;
            }

            /// The casting time the start packet of step k tells, and that the spell went (cast count k + 1).
            bool PathOk(St const& st, uint32 k, uint32 spell, std::string& pathText) const
            {
                CastPath const path = CastPathOf(k);
                int64 const want = Kept(st, k, "castWant");
                bool const timeOk = want == 0 ? path.go == spell : (path.start == spell && path.go == spell && int64(path.castTime) == want);
                pathText = "told " + std::to_string(path.castTime) + " ms (the rule " + std::to_string(want) + ")";
                return timeOk;
            }

            /// A cast of a plain hit: one non-critical log of `spell` in step k's windows in the band the act read, the cost and the casting
            /// time.
            bool PlainCast(St const& st, uint32 k, uint32 spell, char const* name, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(k, spell);
                int64 const lo = Kept(st, k, "lo");
                int64 const hi = Kept(st, k, "hi");
                std::string costText;
                std::string pathText;
                bool const cost = CostOk(st, k, costText);
                bool const path = PathOk(st, k, spell, pathText);
                int64 const amount = logs.empty() ? -1 : int64(logs[0].damage) + int64(logs[0].absorbed) + int64(logs[0].resisted);
                bool const one = spell == kChainLightning ? !logs.empty() : logs.size() == 1;
                bool const inBand = one && !logs[0].crit && WithinBand(amount, lo, hi);
                detail += std::string(detail.empty() ? "" : "; ") + name + ": " + U(uint32(logs.size())) + " logs, the first " + std::to_string(amount) + " against " +
                          std::to_string(lo) + " to " + std::to_string(hi) + ", " + pathText + ", " + costText;
                return inBand && cost && path;
            }

            /// Lava Burst: one log, a crit, in the plain band with the half a spell crit adds, on a Camel holding his Flame Shock.
            bool BurstKey(St const& st, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(kBurstStep, kLavaBurst);
                int64 const lo = Kept(st, kBurstStep, "lo");
                int64 const hi = Kept(st, kBurstStep, "hi");
                std::string costText;
                std::string pathText;
                bool const cost = CostOk(st, kBurstStep, costText);
                bool const path = PathOk(st, kBurstStep, kLavaBurst, pathText);
                int64 const amount = logs.empty() ? -1 : int64(logs[0].damage) + int64(logs[0].absorbed) + int64(logs[0].resisted);
                bool const inBand = logs.size() == 1 && logs[0].crit && WithinBand(amount, lo + lo / 2, hi + hi / 2);
                detail += "; burst: " + U(uint32(logs.size())) + " logs, " + (logs.empty() ? std::string("none") : std::string(logs[0].crit ? "a crit" : "no crit")) + " " + std::to_string(amount) +
                          " against the crit band " + std::to_string(lo + lo / 2) + " to " + std::to_string(hi + hi / 2) + " (the plain band " + std::to_string(lo) + " to " + std::to_string(hi) +
                          "), his Flame Shock on the Camel " + (Kept(st, kBurstStep, "flameHeld") ? "held" : "not held") + ", " + pathText + ", " + costText;
                return inBand && Kept(st, kBurstStep, "flameHeld") == 1 && cost && path;
            }

            /// Flame Shock: the direct log in its band, six ticks in the tick band, the aura's duration and period.
            bool FlameKey(St const& st, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(kFlameStep, kFlameShock);
                int64 const lo = Kept(st, kFlameStep, "lo");
                int64 const hi = Kept(st, kFlameStep, "hi");
                int64 const tlo = Kept(st, kFlameStep, "tlo");
                int64 const thi = Kept(st, kFlameStep, "thi");
                std::vector<uint32> ticks;
                for (uint32 k = kFlameStep; k <= kTicksStep; ++k)
                {
                    std::vector<uint32> const part = TickAmounts(k, kFlameShock);
                    ticks.insert(ticks.end(), part.begin(), part.end());
                }
                bool tickBand = !ticks.empty();
                std::string amounts;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    tickBand = tickBand && WithinBand(int64(ticks[i]), tlo, thi);
                    amounts += (i ? "+" : "") + U(ticks[i]);
                }
                std::string costText;
                std::string pathText;
                bool const cost = CostOk(st, kFlameStep, costText);
                bool const path = PathOk(st, kFlameStep, kFlameShock, pathText);
                int64 const amount = logs.empty() ? -1 : int64(logs[0].damage) + int64(logs[0].absorbed) + int64(logs[0].resisted);
                bool const direct = logs.size() == 1 && !logs[0].crit && WithinBand(amount, lo, hi);
                bool const aura = Kept(st, kFlameStep, "fsHolder") == 1 && Kept(st, kFlameStep, "fsDuration") == 18000 && Kept(st, kFlameStep, "fsPeriod") == 3000;
                detail += "; flame: the direct " + std::to_string(amount) + " against " + std::to_string(lo) + " to " + std::to_string(hi) + ", " + U(uint32(ticks.size())) + " ticks (" +
                          (amounts.empty() ? std::string("none") : amounts) + ") against " + std::to_string(tlo) + " to " + std::to_string(thi) + ", the aura of " +
                          std::to_string(Kept(st, kFlameStep, "fsDuration")) + " ms with a period of " + std::to_string(Kept(st, kFlameStep, "fsPeriod")) + ", " + pathText + ", " + costText;
                return direct && ticks.size() == 6 && tickBand && aura && cost && path;
            }

            /// Frost Shock: the log in its band, the Camel at half its run speed rate and the aura's duration.
            bool FrostKey(St const& st, std::string& detail) const
            {
                std::string text;
                bool const plain = PlainCast(st, kFrostStep, kFrostShock, "frost", text);
                int64 const before = Kept(st, kFrostStep, "rateBefore");
                int64 const after = Kept(st, kFrostStep, "slowRate");
                bool const slow = Kept(st, kFrostStep, "slowHolds") == 1 && before > 0 && std::llabs(after * 2 - before) <= before / 50 + 2 && Kept(st, kFrostStep, "slowMax") == 8000;
                detail += (detail.empty() ? "" : "; ") + text + ", the Camel's run speed rate " + std::to_string(before) + " before and " + std::to_string(after) + " after (millionths), the aura " +
                          (Kept(st, kFrostStep, "slowHolds") ? "held" : "not held") + " for " + std::to_string(Kept(st, kFrostStep, "slowMax")) + " ms";
                return plain && slow;
            }

            /// The shared shock cooldown: the Frost Shock after the Earth Shock is refused as NOT_READY, with its cooldown running and no log.
            bool ShocksKey(St const& st, std::string& detail) const
            {
                int32 const result = CastFailedResult(kRefusedStep, kFrostShock);
                bool const refused = result == int32(SPELL_FAILED_NOT_READY) && Kept(st, kRefusedStep, "cooling") == 1 && HitLogsOf(kRefusedStep, kFrostShock).empty() &&
                                     Kept(st, kEarthStep, "cast") == int64(kEarthShock) && !HitLogsOf(kEarthStep, kEarthShock).empty();
                detail += "; shocks: the second shock refused with result " + std::to_string(result) + " (" + std::string(result == int32(SPELL_FAILED_NOT_READY) ? "NOT_READY" : "other") +
                          "), his cooldown of it " + (Kept(st, kRefusedStep, "cooling") ? "running" : "not running");
                return refused;
            }

            /// Primal Strike: the cost of the first, and the hits that landed each in the weapon's band (a crit in twice it).
            bool StrikeKey(St const& st, std::string& detail) const
            {
                uint32 landed = 0;
                bool inBand = true;
                std::string amounts;
                for (uint32 k = kStrikeFirst; k < kStrikeFirst + kStrikes; ++k)
                {
                    int64 const lo = Kept(st, k, "lo");
                    int64 const hi = Kept(st, k, "hi");
                    std::vector<DamageLog> const logs = DamageLogsOf(k, kPrimalStrike);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        ++landed;
                        int64 const amount = int64(logs[i].damage);
                        bool const fits = logs[i].crit ? WithinBand(amount, lo * 2, hi * 2) : WithinBand(amount, lo, hi);
                        inBand = inBand && fits;
                        amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount) + (logs[i].crit ? "c" : "") + "/" + std::to_string(lo) + ".." + std::to_string(hi);
                    }
                }
                std::string costText;
                bool const cost = CostOk(st, kStrikeFirst, costText);
                bool const cast = Kept(st, kStrikeFirst, "cast") == int64(kPrimalStrike);
                detail += "; strike: " + U(landed) + " hits of three (" + (amounts.empty() ? std::string("none") : amounts) + "), " + costText;
                return landed >= 1 && inBand && cost && cast;
            }

            /// Lightning Shield's orb: at least one in the six swings, each in its band, the charges three less the orbs.
            bool OrbKey(St const& st, std::string& detail) const
            {
                uint32 orbs = 0;
                bool inBand = true;
                std::string amounts;
                for (uint32 k = kSwingFirst; k < kSwingFirst + kSwings; ++k)
                {
                    std::vector<HitLog> const logs = HitLogsOf(k, kShieldOrb);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        ++orbs;
                        int64 const amount = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                        inBand = inBand && !logs[i].crit && WithinBand(amount, Kept(st, kShieldStep, "lo"), Kept(st, kShieldStep, "hi"));
                        amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount);
                    }
                }
                int64 const charges = Kept(st, kSwingFirst + kSwings - 1, "charges");
                bool const held = Kept(st, kShieldStep, "ran") == 1;
                detail += "; orb: " + U(orbs) + " orbs (" + (amounts.empty() ? std::string("none") : amounts) + ") against " + std::to_string(Kept(st, kShieldStep, "lo")) + " to " +
                          std::to_string(Kept(st, kShieldStep, "hi")) + ", the charges left " + std::to_string(charges) + " (three less the orbs is " + std::to_string(3 - int64(orbs)) + ")";
                return held && orbs >= 1 && orbs <= 3 && inBand && charges == 3 - int64(orbs);
            }

            /// Frostbrand: at least one attack in the forty swings, each in its band, the Camel slowed to half its run speed for 8000 ms.
            bool BrandKey(St const& st, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(kBrandStep, kFrostbrandAttack);
                int64 const lo = Kept(st, kBrandStep, "lo");
                int64 const hi = Kept(st, kBrandStep, "hi");
                bool inBand = !logs.empty();
                std::string amounts;
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    int64 const amount = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                    inBand = inBand && !logs[i].crit && WithinBand(amount, lo, hi);
                    amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount);
                }
                int64 const before = Kept(st, kBrandStep, "rateBefore");
                int64 const after = Kept(st, kBrandStep, "slowRate");
                bool const slow = Kept(st, kBrandStep, "slowHolds") == 1 && before > 0 && std::llabs(after * 2 - before) <= before / 50 + 2 && Kept(st, kBrandStep, "slowMax") == 8000;
                bool const enchanted = Kept(st, kImbueStep, "imbued") == 1 && Kept(st, kBrandStep, "enchant") != 0;
                detail += "; brand: " + U(uint32(logs.size())) + " attacks in " + U(kBrandSwings) + " swings (" + (amounts.empty() ? std::string("none") : amounts) + ") against " + std::to_string(lo) +
                          " to " + std::to_string(hi) + ", the Camel's run speed rate " + std::to_string(before) + " before and " + std::to_string(after) + " after (millionths), the aura " +
                          (Kept(st, kBrandStep, "slowHolds") ? "held" : "not held") + " for " + std::to_string(Kept(st, kBrandStep, "slowMax")) + " ms";
                return enchanted && inBand && slow;
            }
        };
    }

    void RegisterShamanNukeKitScenarios(Runner& r)
    {
        r.Register(new ShamanNukeKit());
    }
}
