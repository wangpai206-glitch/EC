#pragma once
#include "../../ai_interface.h"

namespace agents
{
    class random : public Policy
    {
    public:
        random() = default;
        vector<int> choose(const vector<vector<int>> &action_space,
                           const vector<vector<int>> &board,
                           int side) override;
    };
}
