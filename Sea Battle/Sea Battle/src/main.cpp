#include "Game/BattleshipApp.h"
#include "Game/TournamentApp.h"

int main()
{
    //BattleshipApp app;
    GameConfig config{};
    config.enableShotAnimations = true;
    config.tournamentSingleField = false;

    TournamentApp app{config};
    return app.Run();
}
