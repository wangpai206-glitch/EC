#pragma once
#include "../make_game.h"
#include <unordered_map>

namespace agents::eval
{
    using Board = vector<vector<int>>;
    struct Candidate
    {
        vector<int> action;
        Board after;
    };

    int piece_count(const Board &board, int side);
    int goal_dice(const Board &board, int side);
    int win_dice(const Board &board, int side);
    int capture_dice(const Board &board, int attacking_side, int target_id);
    int progress(const Board &before, const Candidate &move);

    // 全部概率先按六个骰点计数，保留精确的同分关系。
    int concentration6(const Board &board, int side);
    int safemax6(const Board &before, int side, const Candidate &move);
    vector<int> support6(const Board &before, int side, const vector<Candidate> &moves);

    using Dice = std::bitset<6>;
    using Masks = std::array<Dice, 13>;
    const Masks &selectable(const Board &board, int side);

    // 每个五进制位存一颗棋子的距离，0 表示已出局。第 t 项为 t 手后仍未达阵的概率。
    inline constexpr int place[] = {1, 5, 25, 125, 625, 3125};
    using RaceTail = std::array<double, 20>;
    const RaceTail &race_tail(int code);
    double race_win(int own, int enemy);
    // 非终局静态竞速估值，side 为下一位掷骰者。
    double race_eval(const Board &board, int side);

    // 评分列、归一化尺度和流派权重使用同一顺序。
    enum Method : size_t
    {
        Concentration,
        Attack,
        Survive,
        Coverage,
        OverallProgress,
        Intercept,
        SafeMax,
        Support,
        Race,
        Flank,
        MethodCount
    };
    using MethodScores = std::array<double, MethodCount>;
    vector<MethodScores> raw_scores(const Board &before, int side, const vector<Candidate> &moves);

    void filter_tactics(const Board &before, int side, vector<Candidate> &moves);

    using Cache = std::unordered_map<string, double>;
    // 搜索局面编码的下标 1～12 对应棋号，13 为行动方，14 为剩余深度。
    string encode(const Board &board, int side, int depth);
    void decode(Board &board, int &side, int &depth, const string &cache_info);
    double board_eval(const Board &board, int side, int depth, Cache &cache);
}
