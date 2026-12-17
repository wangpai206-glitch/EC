#pragma once
#include "../../ai_interface.h"
#include "styles.h"

namespace agents
{
    struct Shortlist
    {
        vector<eval::Candidate> moves;
        bool winning = false;
    };

    // 正式对局与批量调参共用模拟、决胜筛选和同分判断。
    Shortlist shortlist(const vector<vector<int>> &actions, const eval::Board &board,
                        int side, bool tactics_enabled = true);
    vector<size_t> best_indices(const vector<double> &values);

    class greedy : public Policy
    {
        bool tactics_enabled = true;
        virtual vector<double> scores(const eval::Board &board, int side,
                                      const vector<eval::Candidate> &moves) const = 0;

    public:
        // 对照实验仅跳过决胜筛选，直接获胜仍优先。
        void set_tactics(bool enabled) { tactics_enabled = enabled; }
        vector<int> choose(const vector<vector<int>> &action_space,
                           const eval::Board &board, int side) final;
        // 组合策略可以沿用同一条随机序列处理并列动作。
        vector<int> choose_with_rng(const vector<vector<int>> &action_space,
                                    const eval::Board &board, int side, std::mt19937 &rng) const;
    };

    class weighted_greedy : public greedy
    {
        styles::Weights weights;
        vector<double> scores(const eval::Board &board, int side,
                              const vector<eval::Candidate> &moves) const override;

    public:
        explicit weighted_greedy(const styles::Weights &weights) : weights(weights) {}
    };

    // 五个流派共用同一评分流程。别名保留按流派名构造对象的接口。
    template <const styles::Profile &profile>
    class style_greedy final : public weighted_greedy
    {
    public:
        style_greedy() : weighted_greedy(profile.weights) {}
    };

    using breakthrough = style_greedy<styles::breakthrough>;
    using conservative = style_greedy<styles::conservative>;
    using aggressive = style_greedy<styles::aggressive>;
    using balanced = style_greedy<styles::balanced>;
    using vanguard = style_greedy<styles::vanguard>;

    class safemax_random final : public greedy
    {
        vector<double> scores(const eval::Board &board, int side,
                              const vector<eval::Candidate> &moves) const override;
    };

    class racing final : public greedy
    {
        vector<double> scores(const eval::Board &board, int side,
                              const vector<eval::Candidate> &moves) const override;
    };
}
