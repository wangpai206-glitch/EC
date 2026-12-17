#include "evaluation.h"

namespace agents::eval
{
    namespace
    {
        constexpr int value[] = {0, 36, 6, 4, 3};

        // basic states: P
        // P 只取决于该方六颗棋子的存活组合。用棋规生成两张 64 项的表。
        using SelectionTable = std::array<Masks, 64>;
        SelectionTable build_table(int side)
        {
            SelectionTable table{};
            GameState initial;
            initial.reset();
            const int first = side == 1 ? 1 : 7;
            for (unsigned alive = 1; alive < table.size(); ++alive)
            {
                Board board = initial.cells();
                for (auto &row : board)
                    for (int &id : row)
                        if (id >= first && id < first + 6 && !(alive & (1u << (id - first))))
                            id = 0;
                GameState game(board, side, 0);
                for (int d = 1; d <= 6; ++d)
                    for (int id : game.find_targetchess(d))
                        table[alive][id].set(d - 1);
            }
            return table;
        }

        const Masks &masks_for(int side, unsigned alive)
        {
            static const SelectionTable red = build_table(1), blue = build_table(2);
            return side == 1 ? red[alive] : blue[alive];
        }

        // 假设每手都前进一格。缺号时优先选能达阵的棋子，其次选 P/D 较大的，
        // 同分取小号。以这次分配为准，计算首次达阵前的手数分布。
        RaceTail distribution(int code)
        {
            int d[6], count[6]{};
            unsigned alive = 0;
            for (int i = 0; i < 6; ++i)
            {
                d[i] = code / place[i] % 5;
                if (d[i]) alive |= 1u << i;
            }
            // 只用相对编号 1～6，两方共用同一份骰点分配。
            const auto &masks = masks_for(1, alive);
            for (int k = 0; k < 6; ++k)
            {
                int best = -1;
                for (int i = 0; i < 6; ++i)
                {
                    if (!masks[i + 1][k]) continue;
                    if (best < 0 || (d[i] == 1 && d[best] > 1) ||
                        (d[best] > 1 && masks[i + 1].count() * d[best] > masks[best + 1].count() * d[i]))
                        best = i;
                }
                ++count[best];
            }

            // 各子行动次数服从多项分布。将每子次数截在 D-1，
            // 多项式相乘后，第 t 项乘 t! 就是 t 手后无人达阵的概率。
            RaceTail tail{1.0};
            int degree = 0;
            for (int i = 0; i < 6; ++i)
            {
                if (!count[i]) continue;
                for (int t = degree; t >= 0; --t)
                {
                    double term = tail[t];
                    for (int n = 1; n < d[i]; ++n)
                    {
                        term *= count[i] / (6.0 * n);
                        tail[t + n] += term;
                    }
                }
                degree += d[i] - 1;
            }
            double factorial = 1;
            for (int t = 2; t <= degree; ++t)
            {
                factorial *= t;
                tail[t] *= factorial;
            }
            return tail;
        }

        // basic states: D
        int goal_distance(int id, int r, int c)
        {
            const int goal = id <= 6 ? 4 : 0;
            return std::max(std::abs(r - goal), std::abs(c - goal));
        }

        int distance(const Board &board, int id)
        {
            for (int r = 0; r < 5; ++r)
                for (int c = 0; c < 5; ++c)
                    if (board[r][c] == id)
                        return goal_distance(id, r, c);
            throw std::logic_error("Missing piece in position");
        }

        // basic states: S1
        Dice reach(const Board &board, int side, const Masks &masks, int r, int c)
        {
            const int back = side == 1 ? -1 : 1;
            Dice result;
            if (r + back >= 0 && r + back < 5)
                result |= masks[board[r + back][c]];
            if (c + back >= 0 && c + back < 5)
            {
                result |= masks[board[r][c + back]];
                if (r + back >= 0 && r + back < 5)
                    result |= masks[board[r + back][c + back]];
            }
            return result;
        }

        // basic states: S2
        Dice capture(const Board &board, int side, const Masks &masks, int target)
        {
            for (int r = 0; r < 5; ++r)
                for (int c = 0; c < 5; ++c)
                    if (board[r][c] == target)
                        return reach(board, side, masks, r, c);
            return {};
        }

        // 三个取局面差值的方法共用一次遍历。距离为 1~4，12/D 可保持整数精度。
        struct PositionScores
        {
            int survive6 = 0;
            int coverage72 = 0;
            int overall12 = 0;
            int own_code = 0, enemy_code = 0;
            double flank = 0;
        };

        PositionScores position_scores(const Board &board, int side)
        {
            const auto &own = selectable(board, side);
            const auto &enemy = selectable(board, 3 - side);
            PositionScores scores;
            Dice threatened;
            std::array<int, 6> best{};
            for (int r = 0; r < 5; ++r)
            {
                for (int c = 0; c < 5; ++c)
                {
                    const int id = board[r][c];
                    if (!id) continue;
                    const int d = goal_distance(id, r, c);
                    if (d == 0)
                        throw std::logic_error("Score only nonterminal positions");
                    const int digit = d * place[(id - 1) % 6];
                    if (own[id].none())
                    {
                        scores.enemy_code += digit;
                        continue;
                    }
                    scores.own_code += digit;
                    // 侧翼：按可选概率和距离加权，比较偏离主对角线的程度。
                    const double speed = own[id].count() / 6.0 / d;
                    scores.flank += std::abs(r - c) * speed / 4;
                    const int worth = 12 / d;
                    scores.overall12 += worth;
                    scores.survive6 += 6;
                    threatened |= reach(board, 3 - side, enemy, r, c);
                    // 缺号时同一骰点可选两子，覆盖分只取其中更近的一子。
                    for (int k = 0; k < 6; ++k)
                        if (own[id][k])
                            best[k] = std::max(best[k], worth);
                }
            }
            scores.survive6 -= static_cast<int>(threatened.count());
            scores.coverage72 = std::accumulate(best.begin(), best.end(), 0);
            return scores;
        }

        double intercept(const Board &before, const Board &after, int side)
        {
            // 只有被吃掉的敌子会从原位置消失，距离按被吃前的位置计算。
            for (int r = 0; r < 5; ++r)
                for (int c = 0; c < 5; ++c)
                {
                    const int id = before[r][c];
                    if (id != 0 && (id <= 6 ? 1 : 2) != side && id != after[r][c])
                        return 1.0 / goal_distance(id, r, c);
                }
            return 0;
        }
    }

    const Masks &selectable(const Board &board, int side)
    {
        const int first = side == 1 ? 1 : 7;
        unsigned alive = 0;
        for (const auto &row : board)
            for (int id : row)
                if (id >= first && id < first + 6)
                    alive |= 1u << (id - first);
        return masks_for(side, alive);
    }

    const RaceTail &race_tail(int code)
    {
        // 六个五进制位共 5^6 个编码，0 表示全军覆没。
        static const auto table = [] {
            vector<RaceTail> entries(15625);
            for (int c = 1; c < 15625; ++c)
                entries[c] = distribution(c);
            return entries;
        }();
        return table.at(code);
    }

    double race_win(int own, int enemy)
    {
        if (!own || !enemy)
            return own ? 1.0 : 0.0;
        const auto &a = race_tail(own);
        const auto &b = race_tail(enemy);
        // 我方刚落子，敌方先掷。用相同手数达阵时敌方先到。
        double prob = 0;
        for (size_t t = 1; t < a.size(); ++t)
            prob += (a[t - 1] - a[t]) * b[t];
        return prob;
    }

    double race_eval(const Board &board, int side)
    {
        // 叶节点只需要双方的距离编码，避免计算其他贪心指标。
        int code[3]{}; // 1 红，2 蓝
        for (int r = 0; r < 5; ++r)
        {
            for (int c = 0; c < 5; ++c)
            {
                const int id = board[r][c];
                if (!id) continue;
                const int owner = id <= 6 ? 1 : 2;
                code[owner] += goal_distance(id, r, c) * place[(id - 1) % 6];
            }
        }

        // race_win 的第二方先掷骰，求对手的胜率再取补数。
        return std::clamp(1.0 - race_win(code[3 - side], code[side]), 0.0, 1.0);
    }

    int piece_count(const Board &board, int side)
    {
        int count = 0;
        for (const auto &row : board)
            for (int id : row)
                if (id != 0 && (id <= 6 ? 1 : 2) == side)
                    ++count;
        return count;
    }

    int goal_dice(const Board &board, int side)
    {
        const int goal = side == 1 ? 4 : 0;
        return reach(board, side, selectable(board, side), goal, goal).count();
    }

    int win_dice(const Board &board, int side)
    {
        const auto &masks = selectable(board, side);
        const int goal = side == 1 ? 4 : 0;
        Dice winning = reach(board, side, masks, goal, goal);
        if (piece_count(board, 3 - side) == 1)
            for (const auto &row : board)
                for (int id : row)
                    if (id != 0 && (id <= 6 ? 1 : 2) != side)
                        winning |= capture(board, side, masks, id);
        return winning.count();
    }

    int capture_dice(const Board &board, int attacking_side, int target_id)
    {
        return capture(board, attacking_side, selectable(board, attacking_side), target_id).count();
    }

    int concentration6(const Board &board, int side)
    {
        const auto &masks = selectable(board, side);
        int best = 0;
        for (int id = 1; id <= 12; ++id)
            if (masks[id].any())
                best = std::max(best, static_cast<int>(masks[id].count()) * value[distance(board, id)]);
        return best;
    }

    int progress(const Board &before, const Candidate &move)
    {
        const int id = move.action[0];
        return distance(before, id) - distance(move.after, id);
    }

    int safemax6(const Board &before, int side, const Candidate &move)
    {
        return 6 * progress(before, move) - capture_dice(move.after, 3 - side, move.action[0]);
    }

    vector<int> support6(const Board &before, int side, const vector<Candidate> &moves)
    {
        vector<int> scores(moves.size(), 0);
        const auto &masks = selectable(before, side);
        // 用走前局面确定同一名领跑子。并列领先时不指定主力。
        int leader = 0, nearest = 5;
        for (int id = 1; id <= 12; ++id)
        {
            if (masks[id].none())
                continue;
            const int d = distance(before, id);
            if (d < nearest)
            {
                leader = id;
                nearest = d;
            }
            else if (d == nearest)
                leader = 0;
        }
        // 棋子只能向前走。距离小于标准开局时的距离，才算已经推进过。
        static const Board initial = []
        {
            GameState game;
            game.reset();
            return game.cells();
        }();
        if (!leader || nearest >= distance(initial, leader))
            return scores;

        const int old_count = masks[leader].count();
        for (size_t i = 0; i < moves.size(); ++i)
        {
            // 主力被己方吃掉时，新骰点集合为空，支援分为负。
            const int new_count = selectable(moves[i].after, side)[leader].count();
            scores[i] = value[nearest] * (new_count - old_count);
        }
        return scores;
    }

    vector<MethodScores> raw_scores(const Board &before, int side, const vector<Candidate> &moves)
    {
        const PositionScores base = position_scores(before, side);
        const auto support = support6(before, side, moves);
        vector<MethodScores> result;
        result.reserve(moves.size());
        for (size_t i = 0; i < moves.size(); ++i)
        {
            const auto &move = moves[i];
            const PositionScores next = position_scores(move.after, side);
            result.push_back({
                concentration6(move.after, side) / 6.0,
                -concentration6(move.after, 3 - side) / 6.0,
                (next.survive6 - base.survive6) / 6.0,
                (next.coverage72 - base.coverage72) / 72.0,
                (next.overall12 - base.overall12) / 12.0,
                intercept(before, move.after, side),
                safemax6(before, side, move) / 6.0,
                support[i] / 6.0,
                race_win(next.own_code, next.enemy_code),
                next.flank});
        }
        return result;
    }
}
