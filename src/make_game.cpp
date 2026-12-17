#include "make_game.h"
using std::vector;

// read_history 已校验 5×5 棋盘、棋号和动作范围。
GameState::GameState(vector<vector<int>> board_in,
                     int side_in,
                     int counts_in,
                     vector<int> chosen_action_in,
                     string mode_in,
                     string ai_level_in,
                     int userside_in)
    : board(std::move(board_in)),
      chessstate(13, {-1, -1}),
      mode(std::move(mode_in)),
      ai_level(std::move(ai_level_in)),
      counts(counts_in),
      chosen_action(std::move(chosen_action_in)),
      stage(1),
      side(side_in),
      userside(userside_in)
{
    // 棋盘已记录所有存活棋子，读档时据此重建坐标和双方数量。
    chessstate[0] = {0, 0};
    for (int r = 0; r < 5; ++r)
    {
        for (int c = 0; c < 5; ++c)
        {
            int id = board.at(r).at(c);
            if (id == 0)
                continue;
            chessstate.at(id) = {r, c};
            ++chessstate[0][id <= 6 ? 0 : 1];
        }
    }

    if (turn_pending())
    {
        find_targetchess(counts);
        build_action_space();
        if (chosen_action.size() == 1)
        {
            find_valid_move(chosen_action[0]);
        }
    }
    win = judge_win();
}

void GameState::reset()
{
    save_path.clear();
    stage = 1;
    side = 2;
    board.assign({{1, 2, 4, 0, 0}, {3, 5, 0, 0, 0}, {6, 0, 0, 0, 12}, {0, 0, 0, 11, 9}, {0, 0, 10, 8, 7}});
    chessstate.assign({{6, 6}, {0, 0}, {0, 1}, {1, 0}, {0, 2}, {1, 1}, {2, 0}, {4, 4}, {4, 3}, {3, 4}, {4, 2}, {3, 3}, {2, 4}});
    counts = 0;
    userside = 0;
    valid_chess.clear();
    valid_move.clear();
    action_space.clear();
    chosen_action.clear();
}

vector<int> GameState::find_targetchess(int target)
{
    target = (side == 1) ? (target) : (target + 6);
    valid_chess.clear();
    if (chessstate[target][0] != -1 && chessstate[target][1] != -1)
    {
        this->valid_chess.push_back(target);
        return valid_chess;
    }
    else
    {
        if (side == 1)
        {
            int cur1 = target;
            while (chessstate[cur1][0] == -1 && chessstate[cur1][1] == -1)
            {
                if (cur1 <= 0)
                {
                    break;
                }
                cur1 -= 1;
            }
            int cur2 = target;
            while (chessstate[cur2][0] == -1 && chessstate[cur2][1] == -1)
            {
                if (cur2 > 6)
                {
                    break;
                }
                cur2 += 1;
            }
            if (cur1 != 0)
            {
                valid_chess.push_back(cur1);
            }
            if (cur2 != 7)
            {
                valid_chess.push_back(cur2);
            }
            return valid_chess;
        }
        else
        {
            int cur1 = target;
            while (chessstate[cur1][0] == -1 && chessstate[cur1][1] == -1)
            {
                if (cur1 <= 6)
                {
                    break;
                }
                cur1 -= 1;
            }
            int cur2 = target;
            while (cur2 < 13 && chessstate[cur2][0] == -1 && chessstate[cur2][1] == -1)
            {
                cur2 += 1;
            }
            if (cur1 != 6)
            {
                valid_chess.push_back(cur1);
            }
            if (cur2 != 13)
            {
                valid_chess.push_back(cur2);
            }
            return valid_chess;
        }
    }
}

vector<int> GameState::find_valid_move(int targetchess)
{
    vector<int> pos = chessstate[targetchess];
    this->valid_move.clear();
    if (side == 1)
    {
        for (int i{}; i < 3; i++)
        {
            vector<int> move = red_moves[i];
            int newx = pos[0] + move[0];
            int newy = pos[1] + move[1];
            if (newx > 4 || newx < 0 || newy > 4 || newy < 0)
            {
                continue;
            }
            else
            {
                valid_move.push_back(i);
            }
        }
    }
    else if (side == 2)
    {
        for (int i{}; i < 3; i++)
        {
            vector<int> move = blue_moves[i];
            int newx = pos[0] + move[0];
            int newy = pos[1] + move[1];
            if (newx > 4 || newx < 0 || newy > 4 || newy < 0)
            {
                continue;
            }
            else
            {
                valid_move.push_back(i);
            }
        }
    }
    return valid_move;
}

void GameState::update_move(int targetchess, int move)
{
    vector<int> pos = chessstate[targetchess];
    vector<int> delta;
    if (side == 1)
    {
        delta = red_moves[move];
    }
    else
    {
        delta = blue_moves[move];
    }
    int newx = delta[0] + pos[0];
    int newy = delta[1] + pos[1];
    int changing = board[newx][newy];
    if (changing != 0)
    {
        chessstate[changing] = {-1, -1};
        --chessstate[0][changing <= 6 ? 0 : 1];
    }
    board[newx][newy] = targetchess;
    board[pos[0]][pos[1]] = 0;
    chessstate[targetchess] = {newx, newy};
    return;
}

int GameState::judge_win()
{
    if (chessstate[0][0] == 0 || board[0][0] > 6)
    {
        return 2;
    }
    else if (chessstate[0][1] == 0 || (board[4][4] <= 6 && board[4][4] > 0))
    {
        return 1;
    }
    return 0;
}

int GameState::rolldice()
{
    static std::mt19937 gen(std::random_device{}());
    static std::uniform_int_distribution<int> dist(1, 6);
    counts = dist(gen);
    return counts;
}

int GameState::assign_userside()
{
    static std::mt19937 gen(std::random_device{}());
    static std::uniform_int_distribution<int> dist(1, 2);
    userside = dist(gen);
    return userside;
}

void GameState::proceed()
{
    side = (side == 2) ? 1 : 2;
}

const vector<vector<int>> &GameState::build_action_space()
{
    action_space.clear();
    for (int chess : valid_chess)
    {
        vector<int> moves = find_valid_move(chess);
        for (int move : moves)
        {
            action_space.push_back({chess, move});
        }
    }
    return action_space;
}
