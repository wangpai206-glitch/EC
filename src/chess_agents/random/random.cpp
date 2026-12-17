#include "random.h"

vector<int> agents::random::choose(const vector<vector<int>> &action_space,
                                   const vector<vector<int>> &board,
                                   int side)
{
    (void)board;
    (void)side;
    if (action_space.empty())
    {
        return {};
    }
    std::uniform_int_distribution<int> dist(0, static_cast<int>(action_space.size()) - 1);
    return action_space[dist(tiebreak)];
}
