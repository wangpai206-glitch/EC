#include "../evaluation.h"

namespace agents::eval
{
    string encode(const Board &board, int side, int depth)
    {
        // 保留下标 0。A～Y 表示 25 个格子，Z 表示棋子已出局。
        string cache_info(15, 'Z');
        for (int i = 0; i < 5; ++i)
        {
            for (int j = 0; j < 5; ++j)
            {
                int chess_id = board[i][j];
                if (chess_id != 0)
                    cache_info[chess_id] = 'A' + i * 5 + j;
            }
        }
        cache_info[13] = '0' + side;
        cache_info[14] = '0' + depth;
        return cache_info;
    }

    void decode(Board &board, int &side, int &depth, const string &cache_info)
    {
        if (cache_info.size() != 15)
            throw std::invalid_argument("Invalid search key length");

        board.assign(5, vector<int>(5, 0));
        for (int id = 1; id <= 12; ++id)
        {
            if (cache_info[id] == 'Z')
                continue;
            int pos = cache_info[id] - 'A';
            if (pos < 0 || pos >= 25)
                throw std::invalid_argument("Invalid piece position in search key");
            board[pos / 5][pos % 5] = id;
        }
        side = cache_info[13] - '0';
        depth = cache_info[14] - '0';
    }

    double board_eval(const Board &board, int side, int depth, Cache &cache)
    {
        GameState game(board, side, 0);
        int winner = game.judge_win();
        if (winner != 0)
        {
            return winner == side ? 1 : 0;
        }
        if (depth <= 0)
        {
            return race_eval(board, side);
        }

        // 只复用棋盘、行动方和剩余深度都相同的评分。
        const string key = encode(board, side, depth);
        auto it = cache.find(key);
        if (it != cache.end())
            return it->second;

        const auto &masks = selectable(board, side);
        vector<double> chess_scores(13, 0);
        for (int id = 1; id <= 12; id++)
        {
            if (masks[id].none())
            {
                continue;
            }
            vector<int> valid_moves = game.find_valid_move(id);
            double best_move_score = -1;

            for (int move : valid_moves)
            {
                GameState game_new = game;
                game_new.update_move(id, move);
                double p = board_eval(game_new.cells(), 3 - side, depth - 1, cache);
                double move_score = 1 - p;
                if (move_score > best_move_score)
                {
                    best_move_score = move_score;
                    if (best_move_score == 1)
                    {
                        break;
                    }
                }
            }
            chess_scores[id] = best_move_score;
        }
        double total_score = 0;

        for (int dice = 0; dice < 6; dice++)
        {
            double best_score = 0;

            for (int id = 1; id <= 12; id++)
            {
                if (masks[id][dice])
                {
                    best_score = std::max(best_score, chess_scores[id]);
                }
            }

            total_score += best_score;
        }

        const double score = total_score / 6.0;
        cache.emplace(key, score);
        return score;
    }

}
