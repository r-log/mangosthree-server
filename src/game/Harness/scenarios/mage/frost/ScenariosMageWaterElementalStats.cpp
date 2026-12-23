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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Pet.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageWaterElementalStats.cpp
 * @brief Scenarios for the Water Elemental's maximum health and mana (Summon Water Elemental, 31687).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1126 `mage-frost-elemental-stats`: a staged Frost mage's Water Elemental takes its maximum health and mana
     * from his. No pet is built by the stage: he casts Summon Water Elemental (31687) himself, triggered, its cooldown
     * cleared. The retail 4.3.4 sniff (build 15595) shows its maximum health 3946 plus 0.531632 of its master's, and
     * its mana 6400 plus half of his, truncated, at once and again after each change of his maxima. Steps (each read
     * is made at the act of the next step, 800 ms after the one before):
     *  1. the summon;
     *  2. a wait: the summon is read, then the pet's health is set to half its maximum by call;
     *  3. a wait: the pet at half health is read, then Power Word: Fortitude (79105, his maximum health up) is put on
     *     him by call;
     *  4. a wait: the Fortitude is read, then Battle Standard (23033, +15% maximum health, a party area aura) is put on
     *     him by call; the pet in range takes the area aura too;
     *  5. a wait: the Battle Standard is read, then Arcane Brilliance (79058: aura 35, a flat maximum mana that scales
     *     with the level, and aura 317, spell power) is put on him only, by call;
     *  6. a wait: the Brilliance is read; at its read the pet is ended.
     * Each read keeps his maximum health and mana, the pet's current and maximum health and mana, the pet's own
     * stamina and intellect bonus (what an aura on the pet itself would add: 10 health a point of stamina, 15 mana a
     * point of intellect) and whether he and the pet hold 79105, 23033 and 79058. The wanted health is the level's
     * base 3946 plus int(0.531632 x his maximum health), times 1.15 while the pet holds the banner; the wanted mana
     * 6400 plus int(0.5 x his maximum mana). The pet's own bonuses must be 0: the sniff shows no elemental holding a
     * stat aura, so a pet that took one reads BUG, not a match with itself.
     *
     * `elementalStats`: `summon=<pet health>/<wanted>,<pet mana>/<wanted>,fort=<pet health>/<wanted>,banner=<pet
     * health>/<wanted>,brilliance=<pet mana>/<wanted>,follow=<its health's rise>/<its maximum's rise>`; OK when each
     * pair is equal within 1, he held 79105 at the Fortitude's read, 23033 at the banner's and 79058 at the
     * Brilliance's, his maximum health rose at the first two and his maximum mana at the third, and the pet's own
     * bonuses read 0. The follow pair is the pet's health from half its maximum, read in the Fortitude's act before and
     * after its maximum is reckoned (by call, as its next update would, so no regen tick falls between): the retail
     * 4.3.4 sniff moves a pet below full by exactly the change of its maximum (a full one stays full). On the master's
     * code the summon reads the base alone and the Fortitude one twice the base plus three times his stamina (10 health
     * a point of the 0.3 of his stamina it takes). The summoned pet is ended with its owner linked, so the
     * `character_pet` row the summon saved goes with it.
     */
    class MageFrostElementalStats : public MageFrostProofScenario
    {
    public:
        MageFrostElementalStats() : MageFrostProofScenario("mage-frost-elemental-stats", 1126, "elementalStats") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            Step summon = SelfAura(kSummon, kStepMs);
            summon.clearCooldown = true;
            Step half = Wait(kStepMs);
            Step fort = Wait(kStepMs);
            fort.spell = kFortitude;
            Step banner = Wait(kStepMs);
            banner.spell = kBanner;
            Step brilliance = Wait(kStepMs);
            brilliance.spell = kBrilliance;
            return { summon, half, fort, banner, brilliance, Wait(kStepMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 31687: 26 fields, fnv d28624ba
                { 31687, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 510 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79105: 26 fields, fnv 11c93ce8
                { 79105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23033: 26 fields, fnv 82820d00
                { 23033, { { "eff0.present", 1 }, { "eff0.Effect", 35 }, { "eff0.EffectAura", 133 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 11 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31707: 26 fields, fnv 675f7b45
                { 31707, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 255 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRealPointsPerLevel", 1094189056 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33395: 49 fields, fnv 3e2383a1
                { 33395, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 73 }, { "eff0.EffectBonusCoefficient", 1022202216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79058: 49 fields, fnv 603f7a78
                { 79058, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 317 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// Each step's act reads what the step before left. The second step's act then sets the pet's health to half
        /// its maximum, and the third, fourth and fifth put the Fortitude, the banner and the Brilliance. The last
        /// step's read ends the pet.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (atRead)
            {
                if (k + 1 == kSteps)
                {
                    EndElemental(p);
                }
                return;
            }
            if (k == kSummonStep)
            {
                return;
            }
            Pet* pet = p->GetPet();
            std::map<std::string, int64>& reads = st.seen[k].reads;
            reads["pet"] = pet ? 1 : 0;
            reads["ownerHealth"] = int64(p->GetMaxHealth());
            reads["ownerMana"] = int64(p->GetMaxPower(POWER_MANA));
            reads["ownerFort"] = p->Auras().HasAura(kFortitude) ? 1 : 0;
            reads["ownerBanner"] = p->Auras().HasAura(kBanner) ? 1 : 0;
            reads["ownerBrilliance"] = p->Auras().HasAura(kBrilliance) ? 1 : 0;
            if (pet)
            {
                reads["petHealth"] = int64(pet->GetMaxHealth());
                reads["petMana"] = int64(pet->GetMaxPower(POWER_MANA));
                reads["petCurrent"] = pet->IsAlive() ? int64(pet->GetHealth()) : 0;
                reads["staminaBonus"] = int64(pet->GetStat(STAT_STAMINA) - pet->GetCreateStat(STAT_STAMINA));
                reads["intellectBonus"] = int64(pet->GetStat(STAT_INTELLECT) - pet->GetCreateStat(STAT_INTELLECT));
                reads["petFortitude"] = pet->Auras().HasAura(kFortitude) ? 1 : 0;
                reads["petBanner"] = pet->Auras().HasAura(kBanner) ? 1 : 0;
            }
            m_rec.Note("his maximum health " + std::to_string(reads["ownerHealth"]) + ", mana " +
                       std::to_string(reads["ownerMana"]) + "; " +
                       (pet ? "the pet's maximum health " + std::to_string(reads["petHealth"]) + ", mana " +
                                  std::to_string(reads["petMana"]) + ", its health " +
                                  std::to_string(reads["petCurrent"]) + ", its stamina bonus " +
                                  std::to_string(reads["staminaBonus"]) + ", intellect bonus " +
                                  std::to_string(reads["intellectBonus"]) + "; its 79105 " +
                                  HolderOf(pet, kFortitude) + ", its 23033 " + HolderOf(pet, kBanner)
                            : std::string("he has no pet")));
            if (k == kHalfStep)
            {
                if (pet && pet->IsAlive())
                {
                    pet->SetHealth(pet->GetMaxHealth() / 2);
                    m_rec.Note("the pet's health set to half its maximum by call");
                }
            }
            else if (k == kFortStep)
            {
                PutReadyAura(p, kFortitude, kAuraMs, p);
                m_rec.Note("his " + U(kFortitude) + (p->Auras().HasAura(kFortitude) ? " put on him" : " NOT put on him"));
                // the follow, read in this act: his maximum is up now, the pet's is reckoned by its next update;
                // that reckoning is made here by call, so no 4 s health regen tick falls between the two reads
                if (pet && pet->IsAlive())
                {
                    reads["followCurrent"] = int64(pet->GetHealth());
                    reads["followMax"] = int64(pet->GetMaxHealth());
                    pet->UpdateMaxHealth();
                    reads["followCurrentAfter"] = int64(pet->GetHealth());
                    reads["followMaxAfter"] = int64(pet->GetMaxHealth());
                }
            }
            else if (k == kBannerStep)
            {
                PutReadyAura(p, kBanner, kAuraMs, p);
                m_rec.Note("his " + U(kBanner) + (p->Auras().HasAura(kBanner) ? " put on him" : " NOT put on him"));
            }
            else if (k == kBrillianceStep)
            {
                PutReadyAura(p, kBrilliance, kAuraMs, p);
                m_rec.Note("his " + U(kBrilliance) + (p->Auras().HasAura(kBrilliance) ? " put on him" : " NOT put on him"));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            bool ok = true;
            std::string value, detail;
            // the reads: the summon (step 2's act), the pet at half health (3's), the Fortitude (4's), the banner
            // (5's) and the Brilliance (6's)
            const uint32 readSteps[] = { kHalfStep, kFortStep, kBannerStep, kBrillianceStep, kLastStep };
            const char* const names[] = { "summon", "half", "fort", "banner", "brilliance" };
            const char* const holds[] = { "", "", "ownerFort", "ownerBanner", "ownerBrilliance" };
            int64 lastOwnerHealth = kNone, lastOwnerMana = kNone;
            for (size_t i = 0; i < 5; ++i)
            {
                const uint32 k = readSteps[i];
                const int64 pet = Kept(st, k, "pet");
                const int64 ownerHealth = Kept(st, k, "ownerHealth");
                const int64 ownerMana = Kept(st, k, "ownerMana");
                const int64 petHealth = Kept(st, k, "petHealth");
                const int64 petMana = Kept(st, k, "petMana");
                const int64 staminaBonus = Kept(st, k, "staminaBonus");
                const int64 intellectBonus = Kept(st, k, "intellectBonus");
                int64 wantedHealth = kNone, wantedMana = kNone;
                if (pet == 1 && ownerHealth >= 0 && ownerMana >= 0 && petHealth >= 0)
                {
                    double health = double(kBaseHealth + int64(kHealthShare * double(ownerHealth)));
                    if (Kept(st, k, "petBanner") == 1)
                    {
                        health *= kBannerFactor;
                    }
                    wantedHealth = int64(health);
                    wantedMana = kBaseMana + int64(kManaShare * double(ownerMana));
                }
                const bool healthOk = wantedHealth >= 0 && std::llabs(petHealth - wantedHealth) <= 1;
                const bool manaOk = wantedMana >= 0 && petMana >= 0 && std::llabs(petMana - wantedMana) <= 1;
                // the pet's own stat bonuses read 0 (no stat aura reached it), as no elemental in the sniff holds one
                const bool bonusOk = staminaBonus == 0 && intellectBonus == 0;
                // he holds the buff the step before put on him, and the maximum it raises rose
                bool buffOk = true;
                if (i >= 2)
                {
                    buffOk = lastOwnerHealth >= 0 && lastOwnerMana >= 0 && Kept(st, k, holds[i]) == 1 &&
                             (i == 4 ? ownerMana > lastOwnerMana : ownerHealth > lastOwnerHealth);
                }
                ok = ok && healthOk && manaOk && bonusOk && buffOk;
                if (i != 1)
                {
                    value += std::string(value.empty() ? "" : ",") + names[i] + "=";
                    value += (i == 4 ? Shown(petMana) + "/" + Shown(wantedMana)
                                     : Shown(petHealth) + "/" + Shown(wantedHealth));
                    if (i == 0)
                    {
                        value += "," + Shown(petMana) + "/" + Shown(wantedMana);
                    }
                }
                detail += std::string(i ? "; " : "") + names[i] + ": his maximum health " + Shown(ownerHealth) +
                          ", mana " + Shown(ownerMana) + ", the pet's mana " + Shown(petMana) + "/" +
                          Shown(wantedMana) + ", its stamina bonus " + Shown(staminaBonus) + ", intellect bonus " +
                          Shown(intellectBonus) + ", it holds 79105 " + Shown(Kept(st, k, "petFortitude")) +
                          ", 23033 " + Shown(Kept(st, k, "petBanner")) +
                          (buffOk ? "" : ", HIS BUFF NOT HELD OR HIS MAXIMUM NOT UP");
                lastOwnerHealth = ownerHealth;
                lastOwnerMana = ownerMana;
            }

            // the pet below full moves by the change of its maximum when his maximum rises (the Fortitude): read in
            // the Fortitude's act, before and after the pet's reckoning of its maximum
            const int64 halfCurrent = Kept(st, kFortStep, "followCurrent");
            const int64 halfMax = Kept(st, kFortStep, "followMax");
            const int64 fortCurrent = Kept(st, kFortStep, "followCurrentAfter");
            const int64 fortMax = Kept(st, kFortStep, "followMaxAfter");
            const bool followKnown = halfCurrent >= 0 && halfMax >= 0 && fortCurrent >= 0 && fortMax >= 0;
            const int64 maxRise = followKnown ? fortMax - halfMax : kNone;
            const int64 healthRise = followKnown ? fortCurrent - halfCurrent : kNone;
            const bool followOk = followKnown && halfCurrent < halfMax && maxRise > 0 &&
                                  std::llabs(healthRise - maxRise) <= 1;
            ok = ok && followOk;
            value += ",follow=" + Shown(healthRise) + "/" + Shown(maxRise);
            detail += "; the pet at " + Shown(halfCurrent) + " of " + Shown(halfMax) + " before the Fortitude, " +
                      Shown(fortCurrent) + " of " + Shown(fortMax) + " after it";
            detail = "wanted 3946 + int(0.531632 x his maximum health) and 6400 + int(0.5 x his maximum mana), x 1.15 "
                     "under the banner, each within 1, the pet's own stamina and intellect bonus 0, his buffs held "
                     "and his maxima up, and the pet's health up by its maximum's rise within 1; " + detail + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kSummon = 31687;
        static constexpr uint32 kFortitude = 79105;
        static constexpr uint32 kBanner = 23033;
        static constexpr uint32 kBrilliance = 79058;
        static constexpr int32 kAuraMs = 600000;
        static constexpr uint32 kStepMs = 800;
        static constexpr uint32 kReadMs = 300;
        /// The level 85 base row of the Water Elemental (pet_levelstats, world 22.16.044) and its shares of its
        /// master's maxima (the retail 4.3.4 sniff's fit).
        static constexpr int64 kBaseHealth = 3946;
        static constexpr int64 kBaseMana = 6400;
        static constexpr double kHealthShare = 0.531632;
        static constexpr double kManaShare = 0.5;
        static constexpr double kBannerFactor = 1.15;
        static constexpr uint32 kSummonStep = 0;
        static constexpr uint32 kHalfStep = 1;
        static constexpr uint32 kFortStep = 2;
        static constexpr uint32 kBannerStep = 3;
        static constexpr uint32 kBrillianceStep = 4;
        static constexpr uint32 kLastStep = 5;
        static constexpr size_t kSteps = 6;

        /// The pet ended as a pet made by a summon spell is ended (the rule of StagedWarlockScenario.h's
        /// EndSummonedDemon): Pet::Unsummon in its delete mode with the owner linked, so that the `character_pet` row
        /// the summon saved (Spell::EffectSummonPet ends in SavePetToDB(PET_SAVE_AS_CURRENT)) goes again.
        void EndElemental(Player* p)
        {
            if (Pet* pet = p->GetPet())
            {
                pet->Unsummon(PET_SAVE_AS_DELETED);
                m_rec.Note("his pet ended");
            }
        }
    };

    void RegisterMageWaterElementalStatsScenarios(Runner& r)
    {
        r.Register(new MageFrostElementalStats());
    }
}
