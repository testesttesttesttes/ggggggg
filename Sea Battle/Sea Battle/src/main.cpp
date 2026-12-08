#include "Game/BattleshipApp.h"
#include "Game/TournamentApp.h"

int main()
{
    //BattleshipApp app;
    TournamentApp app;
    // Анимации к выстрелам
    app.SetShotAnimationsEnabled(true);
    // Режим с двумя/одним полями
    app.SetSingleFieldMode(true);
    return app.Run();
}