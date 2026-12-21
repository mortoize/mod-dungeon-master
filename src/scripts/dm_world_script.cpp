/*
 * mod-dungeon-master — dm_world_script.cpp
 * Server lifecycle hooks: config load, startup, update tick, shutdown.
 */

#include "DMAccess.h"
#include "DMConfig.h"
#include "FeatureAccessMgr.h"
#include "DMExpeditionRuntime.h"
#include "DMGearAssessment.h"
#include "DMRewardService.h"
#include "DungeonMasterMgr.h"
#include "Log.h"
#include "RoguelikeMgr.h"
#include "ScriptMgr.h"

using namespace DungeonMaster;

class dm_world_script : public WorldScript
{
public:
    dm_world_script() : WorldScript("dm_world_script") {}

    void OnAfterConfigLoad(bool reload) override
    {
        sDMConfig->LoadConfig(reload);
        LoadExpeditionSettings();
        if (_started)
            FeatureAccessMgr::Instance().SetEnabled(Access::Permission, sDMConfig->IsEnabled());

        if (reload && _started && sDMConfig->IsEnabled())
            Gear::LoadGearReferenceCatalog();
    }

    void OnStartup() override
    {
        _started = true;
        Access::Initialize();
        InitializeRewardService();
        if (!sDMConfig->IsEnabled())
        {
            LOG_INFO("module", "DungeonMaster: Disabled in configuration.");
            return;
        }

        Gear::LoadGearReferenceCatalog();
        LoadGeneratedModelBounds();
        sDungeonMasterMgr->Initialize();
        sRoguelikeMgr->Initialize();

        LOG_INFO("module", "===============================================");
        LOG_INFO("module", " Dungeon Master Module — Ready");
        LOG_INFO("module", " {} difficulties | {} themes | {} dungeons",
            sDMConfig->GetDifficulties().size(),
            sDMConfig->GetThemes().size(),
            sDMConfig->GetDungeons().size());
        LOG_INFO("module", " Level band: +/-{} | Max concurrent: {}",
            sDMConfig->GetLevelBand(), sDMConfig->GetMaxConcurrentRuns());
        LOG_INFO("module", "===============================================");
    }

    void OnShutdown() override
    {
        ShutdownRewardService();
        if (!sDMConfig->IsEnabled()) return;
        LOG_INFO("module", "DungeonMaster: Shutdown — {} sessions active.",
            sDungeonMasterMgr->GetActiveSessionCount());
    }

    void OnUpdate(uint32 diff) override
    {
        if (sDMConfig->IsEnabled())
            Gear::RefreshGearReferenceCatalog();

        Access::Update();
        UpdateRewardService(diff);
        if (sDMConfig->IsEnabled() || sDungeonMasterMgr->GetActiveSessionCount() > 0
            || sRoguelikeMgr->GetActiveRunCount() > 0)
        {
            sDungeonMasterMgr->Update(diff);
            sRoguelikeMgr->Update(diff);
        }
    }

private:
    bool _started = false;
};

void AddSC_dm_world_script()
{
    new dm_world_script();
}
