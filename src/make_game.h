#pragma once
#include <bits/stdc++.h>

using std::string;
using std::vector;

class GameState
{
private:
    // valid moves for red and blue.
    inline static const vector<vector<int>> red_moves{{0, 1}, {1, 0}, {1, 1}};      // red: right,down,rightdown
    inline static const vector<vector<int>> blue_moves{{0, -1}, {-1, 0}, {-1, -1}}; // blue: left, up, leftup
    vector<vector<int>> board;                                        // board state, with 5*5 board, mark 0 with no chess, index correspondent to the index of chessstate.

    // chess state of both sides, store position of every surviving chess, and mark (-1,-1) for the dead.
    vector<vector<int>> chessstate; // The first position record surviving number of each side, next 6 is for red, last 6 is for blue. It's correspondent to the indexes on the board.

    int win{}; // 1 for red, 2 for blue, 0 for not_decided
    vector<int> valid_chess{};
    vector<int> valid_move{};

public:
    string mode;
    string ai_level;
    string save_path;                   // 本局读入或上次保存的文件，重开时清空。
    int counts{};                       // random dice number from 1 to 6 (0 means not rolled yet)
    vector<vector<int>> action_space{}; // each element: {piece_id, move_id}
    vector<int> chosen_action{};        // chosen {piece_id, move_id} of current turn
    vector<string> red_available_move{"right", "down", "right_down"};
    vector<string> blue_available_move{"left", "up", "left_up"};
    int stage{};    // we divide a game into 5 stages, in order to store gaming updates
    int side{};     // split different sides, 1 for Red and 2 for Blue.
    int userside{}; // 1 for Red, 2 for Blue, 0 for unassigned (human mode)
    GameState() = default;
    GameState(vector<vector<int>> board_in,
              int side_in,
              int counts_in,
              vector<int> chosen_action_in = {},
              string mode_in = "human",
              string ai_level_in = "",
              int userside_in = 0);
    const vector<vector<int>> &cells() const { return board; }
    void reset();
    vector<int> find_targetchess(int target);
    vector<int> find_valid_move(int targetchess);
    void update_move(int targetchess, int move);
    int judge_win();
    int rolldice();
    int assign_userside();
    void proceed();
    const vector<vector<int>> &build_action_space();
    // 掷骰后，空动作表示待选子，只有棋号表示待选方向。
    bool turn_pending() const { return counts >= 1 && counts <= 6 && chosen_action.size() < 2; }
    bool write_history(const string &path = "");
    bool read_history(const string &path);
    static string next_history_path(const string &dir = "game_history");
    vector<string> chess_index_map{"wrong index", "RED 1", "RED 2", "RED 3", "RED 4", "RED 5", "RED 6", "BLUE 1", "BLUE 2", "BLUE 3", "BLUE 4", "BLUE 5", "BLUE 6"};
};
