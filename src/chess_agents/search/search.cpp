#include "search.h"
#include "../evaluation.h"

namespace agents
{
    vector<int> search::choose(
        const vector<vector<int>> &action_space,
        const vector<vector<int>> &board,
        int side)
    {
        if (action_space.empty())
            return {};
        if (action_space.size() == 1)
            return action_space.front();

        const int remaining_pieces = eval::piece_count(board, 1) + eval::piece_count(board, 2);
        if (remaining_pieces > threshold)
            return opening_policy.choose_with_rng(action_space, board, side, tiebreak);

        // 本回合已经掷骰，只模拟 action_space 中的合法动作。
        const GameState game(board, side, 0);
        vector<eval::Board> next_boards;
        next_boards.reserve(action_space.size());

        for (const auto &action : action_space)
        {
            GameState next = game;
            next.update_move(action[0], action[1]);
            if (next.judge_win() == side)
                return action;
            next_boards.push_back(next.cells());
        }

        // 当前动作占一手，剩余搜索从对方掷骰前开始。
        const int remaining = std::max(1, max_depth) - 1;
        // 本次选招的所有候选动作和递归分支共用一张表。
        eval::Cache cache;
        vector<double> scores;
        for (const auto &after : next_boards)
        {
            double opponent_score = eval::board_eval(after, 3 - side, remaining, cache);
            scores.push_back(1.0 - opponent_score);
        }

        const double best = *std::max_element(scores.begin(), scores.end());
        vector<size_t> best_indices;
        for (size_t i = 0; i < scores.size(); ++i)
        {
            if (best - scores[i] <= 1e-12)
                best_indices.push_back(i);
        }
        if (best_indices.size() == 1)
            return action_space[best_indices.front()];

        std::uniform_int_distribution<size_t> pick(0, best_indices.size() - 1);
        return action_space[best_indices[pick(tiebreak)]];
    }
}
