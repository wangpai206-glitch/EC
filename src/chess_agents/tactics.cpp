#include "evaluation.h"
#include "../make_game.h"

namespace agents::eval
{
    namespace
    {
        // 各项都按整数比较，并列的动作按原顺序进入下一项。
        template <typename Score>
        void keep_best(vector<Candidate> &moves, Score score)
        {
            if (moves.size() < 2)
                return;

            int best = std::numeric_limits<int>::lowest();
            vector<Candidate> tied;
            for (auto &move : moves)
            {
                const int value = score(move);
                if (value > best)
                {
                    best = value;
                    tied.clear();
                }
                if (value == best)
                    tied.push_back(std::move(move));
            }
            moves = std::move(tied);
        }

        // 敌方独子使所有骰点对应同一组走法，用骰点 1 枚举即可。
        int anti_survive(const Board &after, int side)
        {
            const GameState enemy_turn(after, 3 - side, 1);
            int worst = 6;
            for (const auto &reply : enemy_turn.action_space)
            {
                GameState position = enemy_turn;
                position.update_move(reply[0], reply[1]);
                if (position.judge_win() != 0)
                    return -1; // 敌方可以立即取胜，劣于所有非终局应手。

                // 敌方会选择最安全的落点。它也可能吃掉我方棋子，须重算骰点。
                worst = std::min(worst, capture_dice(position.cells(), side, reply[0]));
            }
            return worst;
        }
    }

    void filter_tactics(const Board &before, int side, vector<Candidate> &moves)
    {
        if (moves.size() < 2)
            return;

        const int enemy = 3 - side;
        const bool own_goal = goal_dice(before, side) > 0;
        const bool enemy_goal = goal_dice(before, enemy) > 0;
        const bool own_last = piece_count(before, side) == 1;
        const bool enemy_last = piece_count(before, enemy) == 1;
        if (!own_goal && !enemy_goal && !own_last && !enemy_last)
            return;

        // 先防败。己方仅剩一子时，歼灭风险也在这个骰点并集内。
        keep_best(moves, [&](const Candidate &m) { return -win_dice(m.after, enemy); });
        if (enemy_goal)
            keep_best(moves, [&](const Candidate &m) { return -concentration6(m.after, enemy); });
        if (own_goal)
        {
            keep_best(moves, [&](const Candidate &m) { return concentration6(m.after, side); });
            keep_best(moves, [&](const Candidate &m) { return goal_dice(m.after, side); });
        }
        if (enemy_last)
            keep_best(moves, [&](const Candidate &m) { return anti_survive(m.after, side); });
        if (own_last)
            keep_best(moves, [&](const Candidate &m) { return safemax6(before, side, m); });
    }
}
