#pragma once
#include "../evaluation.h"

namespace agents::styles
{
    using Weights = eval::MethodScores;

    // 每种方法的顺序与 raw_scores 和 README 权重表一致。
    // 集中、攻击、生存、覆盖、整体推进、拦截、安全推进、后方支援、静态竞速、侧翼
    inline constexpr Weights scales{1, 1, 1.0 / 6, 1.0 / 36, 1.0 / 6, 1.0 / 3, 1.0 / 6, 1, .15, .05};

    static_assert([] {
        for (double scale : scales)
            if (scale <= 0) return false;
        return true;
    }(), "Every method needs a positive normalization scale");

    struct Profile
    {
        const char *name;
        Weights initial; // 用于复现调参前的对照组
        Weights weights; // 游戏和互赛使用
    };

    inline constexpr Profile breakthrough{
        "breakthrough",
        {0.4875, 0, 0, 0, 0, 0, 0.2625, 0.25},
        {0.23, 0, 0, 0, 0, 0, 0.03, 0.74}};
    inline constexpr Profile conservative{
        "conservative",
        {0, 0, 0.40, 0.20, 0.15, 0, 0.25, 0},
        {0, 0, 0.08, 0.77, 0.02, 0, 0.13, 0}};
    inline constexpr Profile aggressive{
        "aggressive",
        {0, 0.35, 0.10, 0, 0, 0.25, 0.30, 0},
        {0, 0.16, 0.05, 0, 0, 0.16, 0.63, 0}};
    inline constexpr Profile balanced{
        "balanced",
        {0.15, 0.15, 0.15, 0.15, 0.10, 0.15, 0.15, 0},
        {0.55, 0.24, 0.04, 0.01, 0.02, 0.08, 0.06, 0}};

    // 初值和调参结果各自只保留 SafeMax、Race、Flank，按原比例归一化。
    inline constexpr Profile vanguard{
        "vanguard",
        {0, 0, 0, 0, 0, 0, 40.0 / 380, 0, 320.0 / 380, 20.0 / 380},
        {0, 0, 0, 0, 0, 0, 52.0 / 778, 0, 467.0 / 778, 259.0 / 778}};

    inline constexpr std::array<Profile, 5> all{breakthrough, conservative, aggressive, balanced, vanguard};

    // 每种方法在所有候选动作之间独立归一化。
    vector<eval::MethodScores> normalize(vector<eval::MethodScores> scores);
    vector<double> combine(const vector<eval::MethodScores> &scores, const Weights &weights);
}
