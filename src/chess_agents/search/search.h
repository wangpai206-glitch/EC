#pragma once
#include "../../ai_interface.h"
#include "../greedy/greedy.h"

namespace agents
{
    class search : public Policy
    {
    private:
        int max_depth;
        int threshold;
        vanguard opening_policy;

    public:
        // 总剩子数 <= threshold 时搜索，depth 包含当前动作。
        explicit search(int depth = 5, int threshold = 8)
            : max_depth(depth), threshold(threshold) {}
        vector<int> choose(const vector<vector<int>> &action_space,
                           const vector<vector<int>> &board,
                           int side) override;
    };
}
