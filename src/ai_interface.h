#pragma once
#include "make_game.h"
#include <memory>
using std::make_unique;
using std::unique_ptr;
using std::vector;

class Policy
{
protected:
    std::mt19937 tiebreak{std::random_device{}()};

public:
    struct Algorithm
    {
        string name;
        vector<string> styles; // 无流派时，算法名本身就是可创建的策略名。
    };

    Policy() = default;
    virtual ~Policy() = default;
    void seed_tiebreak(unsigned seed) { tiebreak.seed(seed); }
    static const vector<Algorithm> &list_algorithms();
    static vector<string> list_policies();
    static string canonical_name(const string &name);
    static unique_ptr<Policy> create_policy(const string &user_order);
    virtual vector<int> choose(const vector<vector<int>> &action_space,
                               const vector<vector<int>> &board,
                               int side) = 0; //{target_chess, target_move}
};
