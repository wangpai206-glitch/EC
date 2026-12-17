#include "ai_interface.h"
#include "chess_agents/random/random.h"
#include "chess_agents/greedy/greedy.h"
#include "chess_agents/search/search.h"
using std::make_unique;

const vector<Policy::Algorithm> &Policy::list_algorithms()
{
    static const vector<Algorithm> algorithms = {
        {"random", {}},
        {"greedy", {"safemax_random", "breakthrough", "conservative", "aggressive", "balanced", "racing", "vanguard"}},
        {"search", {}}};
    return algorithms;
}

vector<string> Policy::list_policies()
{
    vector<string> policies;
    for (const auto &algorithm : list_algorithms())
    {
        if (algorithm.styles.empty())
            policies.push_back(algorithm.name);
        else
            policies.insert(policies.end(), algorithm.styles.begin(), algorithm.styles.end());
    }
    return policies;
}

// 兼容旧存档和互赛命令。新局菜单中的 greedy 只负责展开流派。
string Policy::canonical_name(const string &name)
{
    if (name == "greedy" || name == "supported_breakthrough")
        return "breakthrough";
    return name;
}

unique_ptr<Policy> Policy::create_policy(const string &user_order)
{
    const string name = canonical_name(user_order);
    if (name == "random")
        return make_unique<agents::random>();
    if (name == "breakthrough")
        return make_unique<agents::breakthrough>();
    if (name == "safemax_random")
        return make_unique<agents::safemax_random>();
    if (name == "conservative")
        return make_unique<agents::conservative>();
    if (name == "aggressive")
        return make_unique<agents::aggressive>();
    if (name == "balanced")
        return make_unique<agents::balanced>();
    if (name == "racing")
        return make_unique<agents::racing>();
    if (name == "vanguard")
        return make_unique<agents::vanguard>();
    if (name == "search")
        return make_unique<agents::search>();

    return nullptr;
}
