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

#include "Scenario.h"
#include "Harness.h"
#include "RecordedScenario.h"
#include "SpellRecorder.h"
#include "SpellScenario.h"
#include "StagedCasterScenario.h"
#include "Creature.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "DBCStores.h"
#include "Pet.h"
#include "scenarios/mage/MageScenarioHelpers.h"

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
     * cleared. The retail 4.3.4 sniff (build 15595) shows its maximum health 3946 plus 0.531632 of its master's, and its
     * mana 6400 plus half of his, truncated, at once and again after each change of his maxima. Steps (each read is
     * made at the act of the next step, 800 ms after the one before):
     *  1. the summon;
     *  2. a wait: the summon is read, then Power Word: Fortitude (79105, his maximum health up) is put on him by call;
     *  3. a wait: the Fortitude is read, then Battle Standard (23033, +15% maximum health, a party area aura) is put on
     *     him by call; the pet in range takes the area aura too;
     *  4. a wait: the Battle Standard is read; at its read the pet is ended.
     * Each read keeps his maximum health and mana, the pet's, the pet's own stamina and intellect bonus (its
     * Fortitude and the like: 10 health a point of stamina, 15 mana a point of intellect) and whether it holds 79105
     * and 23033. The wanted health is the level's base 3946 plus int(0.531632 x his maximum health) plus ten times its
     * own stamina bonus, times 1.15 while it holds the banner; the wanted mana 6400 plus int(0.5 x his maximum mana)
     * plus fifteen times its intellect bonus.
     *
     * `elementalStats`: `summon=<pet health>/<wanted>,<pet mana>/<wanted>,fort=<pet health>/<wanted>,banner=<pet
     * health>/<wanted>`; OK when each pair is equal within 1. On the master's code the summon reads the base alone
     * and the Fortitude one about twice the base plus three tenths of his stamina.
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
            Step fort = Wait(kStepMs);
            fort.spell = kFortitude;
            Step banner = Wait(kStepMs);
            banner.spell = kBanner;
            return { summon, fort, banner, Wait(kStepMs) };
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
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// Step 2 and 3's act: what the step before left, read first, then the buff the step puts; step 4's act reads
        /// the last. The last step's read ends the pet.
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
            if (pet)
            {
                reads["petHealth"] = int64(pet->GetMaxHealth());
                reads["petMana"] = int64(pet->GetMaxPower(POWER_MANA));
                reads["staminaBonus"] = int64(pet->GetStat(STAT_STAMINA) - pet->GetCreateStat(STAT_STAMINA));
                reads["intellectBonus"] = int64(pet->GetStat(STAT_INTELLECT) - pet->GetCreateStat(STAT_INTELLECT));
                reads["petFortitude"] = pet->HasAura(kFortitude) ? 1 : 0;
                reads["petBanner"] = pet->HasAura(kBanner) ? 1 : 0;
            }
            m_rec.Note("his maximum health " + std::to_string(reads["ownerHealth"]) + ", mana " +
                       std::to_string(reads["ownerMana"]) + "; " +
                       (pet ? "the pet's maximum health " + std::to_string(reads["petHealth"]) + ", mana " +
                                  std::to_string(reads["petMana"]) + ", its stamina bonus " +
                                  std::to_string(reads["staminaBonus"]) + ", intellect bonus " +
                                  std::to_string(reads["intellectBonus"]) + "; its 79105 " +
                                  HolderOf(pet, kFortitude) + ", its 23033 " + HolderOf(pet, kBanner)
                            : std::string("he has no pet")));
            if (k == kFortStep)
            {
                PutReadyAura(p, kFortitude, kAuraMs, p);
                m_rec.Note("his " + U(kFortitude) + (p->HasAura(kFortitude) ? " put on him" : " NOT put on him"));
            }
            else if (k == kBannerStep)
            {
                PutReadyAura(p, kBanner, kAuraMs, p);
                m_rec.Note("his " + U(kBanner) + (p->HasAura(kBanner) ? " put on him" : " NOT put on him"));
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
            const uint32 readSteps[] = { kFortStep, kBannerStep, kLastStep };
            const char* const names[] = { "summon", "fort", "banner" };
            for (size_t i = 0; i < 3; ++i)
            {
                const uint32 k = readSteps[i];
                const int64 pet = Kept(st, k, "pet");
                const int64 ownerHealth = Kept(st, k, "ownerHealth");
                const int64 ownerMana = Kept(st, k, "ownerMana");
                const int64 petHealth = Kept(st, k, "petHealth");
                const int64 petMana = Kept(st, k, "petMana");
                int64 wantedHealth = kNone, wantedMana = kNone;
                if (pet == 1 && ownerHealth >= 0 && petHealth >= 0)
                {
                    double health = double(kBaseHealth + int64(kHealthShare * double(ownerHealth))) +
                                    10.0 * double(Kept(st, k, "staminaBonus"));
                    if (Kept(st, k, "petBanner") == 1)
                    {
                        health *= kBannerFactor;
                    }
                    wantedHealth = int64(health);
                    wantedMana = kBaseMana + int64(kManaShare * double(ownerMana)) +
                                 15 * Kept(st, k, "intellectBonus");
                }
                const bool healthOk = wantedHealth >= 0 && std::llabs(petHealth - wantedHealth) <= 1;
                const bool manaOk = wantedMana >= 0 && std::llabs(petMana - wantedMana) <= 1;
                ok = ok && healthOk && (i > 0 || manaOk);
                value += std::string(i ? "," : "") + names[i] + "=" + Shown(petHealth) + "/" + Shown(wantedHealth);
                if (i == 0)
                {
                    value += "," + Shown(petMana) + "/" + Shown(wantedMana);
                }
                detail += std::string(i ? "; " : "") + names[i] + ": his maximum health " + Shown(ownerHealth) +
                          ", mana " + Shown(ownerMana) + ", the pet's mana " + Shown(petMana) + "/" +
                          Shown(wantedMana) + ", it holds 79105 " + Shown(Kept(st, k, "petFortitude")) + ", 23033 " +
                          Shown(Kept(st, k, "petBanner"));
            }
            detail = "wanted 3946 + int(0.531632 x his maximum health) and 6400 + int(0.5 x his maximum mana), plus the "
                     "pet's own stamina and intellect bonus, x 1.15 under the banner, each within 1; " + detail + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kSummon = 31687;
        static constexpr uint32 kFortitude = 79105;
        static constexpr uint32 kBanner = 23033;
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
        static constexpr uint32 kFortStep = 1;
        static constexpr uint32 kBannerStep = 2;
        static constexpr uint32 kLastStep = 3;
        static constexpr size_t kSteps = 4;

        /// ScenariosControl.cpp's EndPet order: the owner guid cleared first, then the pet guid, the removal.
        void EndElemental(Player* p)
        {
            Pet* pet = p->GetPet();
            if (!pet)
            {
                return;
            }
            pet->SetOwnerGuid(ObjectGuid());
            p->SetPet(NULL);
            pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
            m_rec.Note("his pet ended");
        }
    };

    void RegisterMageWaterElementalStatsScenarios(Runner& r)
    {
        r.Register(new MageFrostElementalStats());
    }
}
