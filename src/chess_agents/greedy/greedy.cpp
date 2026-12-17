#include "greedy.h"

namespace agents
{
    using eval::Board;
    using eval::Candidate;
    using eval::MethodScores;

    Shortlist shortlist(const vector<vector<int>> &actions, const Board &board, int side,
                        bool tactics_enabled)
    {
        GameState initial(board, side, 0);
        Shortlist result;
        for (const auto &action : actions)
        {
            GameState next = initial;
            next.update_move(action[0], action[1]);
            const bool won = next.judge_win() == side;
            if (won && !result.winning)
            {
                result.moves.clear();
                result.winning = true;
            }
            if (won == result.winning)
                result.moves.push_back({action, next.cells()});
        }
        if (!result.winning && tactics_enabled)
            eval::filter_tactics(board, side, result.moves);
        return result;
    }

    vector<size_t> best_indices(const vector<double> &values)
    {
        if (values.empty())
            return {};
        const double best = *std::max_element(values.begin(), values.end());
        vector<size_t> indices;
        for (size_t i = 0; i < values.size(); ++i)
            if (best - values[i] <= 1e-12)
                indices.push_back(i);
        return indices;
    }

    vector<int> greedy::choose(const vector<vector<int>> &action_space,
                               const Board &board, int side)
    {
        return choose_with_rng(action_space, board, side, tiebreak);
    }

    vector<int> greedy::choose_with_rng(const vector<vector<int>> &action_space,
                                        const Board &board, int side, std::mt19937 &rng) const
    {
        if (action_space.empty())
            return {};
        if (action_space.size() == 1)
            return action_space.front();

        const auto options = shortlist(action_space, board, side, tactics_enabled);
        const auto &moves = options.moves;
        if (moves.size() == 1)
            return moves.front().action;

        // 多个立即获胜动作等价，终局无需计算距离倒数。
        auto best = best_indices(options.winning ? vector<double>(moves.size(), 1.0)
                                                 : scores(board, side, moves));
        if (best.size() == 1)
            return moves[best.front()].action;
        std::uniform_int_distribution<size_t> pick(0, best.size() - 1);
        return moves[best[pick(rng)]].action;
    }

    vector<double> safemax_random::scores(const Board &board, int side,
                                         const vector<Candidate> &moves) const
    {
        vector<double> values;
        for (const auto &move : moves)
            values.push_back(eval::safemax6(board, side, move));
        return values;
    }

    vector<double> racing::scores(const Board &board, int, const vector<Candidate> &moves) const
    {
        vector<double> values;
        for (const auto &move : moves)
            values.push_back(eval::progress(board, move));
        return values;
    }

    vector<MethodScores> styles::normalize(vector<MethodScores> scores)
    {
        if (scores.empty())
            return scores;

        for (size_t k = 0; k < scales.size(); ++k)
        {
            double mean = 0;
            for (const auto &move : scores)
                mean += move[k];
            mean /= scores.size();
            const double temperature = scales[k] / std::log(3.0);
            for (auto &move : scores)
                move[k] = 1.0 / (1.0 + std::exp(-(move[k] - mean) / temperature));
        }
        return scores;
    }

    vector<double> styles::combine(const vector<MethodScores> &scores, const Weights &weights)
    {
        vector<double> values;
        values.reserve(scores.size());
        for (const auto &move : scores)
            values.push_back(std::inner_product(move.begin(), move.end(), weights.begin(), 0.0));
        return values;
    }

    vector<double> weighted_greedy::scores(const Board &board, int side,
                                          const vector<Candidate> &moves) const
    {
        const auto matrix = styles::normalize(eval::raw_scores(board, side, moves));
        return styles::combine(matrix, weights);
    }
}
