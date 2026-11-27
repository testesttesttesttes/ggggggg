#pragma once
#include "BattleField.h"

struct ReplayAction
{
    uint8_t shooterIndex = 0; // 0 - Игрок 1, 1 - Игрок 2 / Бот
    Coord target;
    ShotResult result = ShotResult::Miss;
};

struct MatchReplayData
{
    std::wstring title;
    std::wstring player1Name;
    std::wstring player2Name;
    std::wstring winnerName;
    std::vector<Ship> player1Ships;
    std::vector<Ship> player2Ships;
    std::vector<ReplayAction> actions;
};

class MatchRecorder final
{
public:
    static bool SaveReplay(const MatchReplayData& data, std::wstring& outFilePath);

    [[nodiscard]]
    static std::vector<std::filesystem::path> GetSavedReplays();

    [[nodiscard]]
    static std::optional<MatchReplayData> LoadReplay(const std::filesystem::path& filePath);
};