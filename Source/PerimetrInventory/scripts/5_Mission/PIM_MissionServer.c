modded class MissionServer
{
    override void OnMissionStart()
    {
        super.OnMissionStart();
        PIM_Service.SpawnPoints();
    }
}

