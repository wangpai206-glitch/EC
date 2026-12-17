#include "make_game.h"
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

// 例如 game120803.txt 表示 12 月 8 日的第 3 局。只在新局首次保存时编号。
string GameState::next_history_path(const string &dir)
{
    std::time_t now = std::time(nullptr);
    std::ostringstream date;
    date << std::put_time(std::localtime(&now), "game%m%d");
    const string prefix = date.str();

    int last = 0;
    std::error_code ec;
    for (const auto &entry : fs::directory_iterator(dir, ec))
    {
        string name = entry.path().stem().string();
        if (entry.path().extension() != ".txt" || name.rfind(prefix, 0) != 0)
            continue;

        std::istringstream suffix(name.substr(prefix.size()));
        int number;
        if (suffix >> number && suffix.eof())
            last = std::max(last, number);
    }

    std::ostringstream file;
    file << prefix << std::setfill('0') << std::setw(2) << last + 1LL << ".txt";
    return (fs::path(dir) / file.str()).string();
}

bool GameState::write_history(const string &path)
{
    fs::path target = path.empty() ? save_path : path;
    if (target.empty())
        target = next_history_path();

    std::error_code ec;
    if (target.has_parent_path())
        fs::create_directories(target.parent_path(), ec);
    if (ec || board.size() != 5)
        return false;

    // 先写临时文件，全部写完再替换上次的存档。
    string temp = target.string() + ".tmp";
    std::ofstream out(temp);
    if (!out)
        return false;

    out << "VERSION 1\n"
        << "MODE " << (mode.empty() ? "human" : mode) << '\n'
        << "AI_LEVEL " << (ai_level.empty() ? "NONE" : ai_level) << '\n'
        << "USERSIDE " << userside << '\n'
        << "SIDE " << side << '\n'
        << "COUNTS " << counts << '\n';

    // 先写动作长度，再写已选择的棋号和方向。
    out << "CHOSEN_ACTION " << chosen_action.size();
    for (int value : chosen_action)
        out << ' ' << value;

    out << "\nBOARD\n";
    for (const auto &row : board)
    {
        for (int c = 0; c < 5; ++c)
            out << row[c] << (c == 4 ? '\n' : ' ');
    }

    out.close();
    if (out)
        fs::rename(temp, target, ec);
    if (!out || ec)
    {
        fs::remove(temp, ec);
        return false;
    }
    save_path = target.string();
    return true;
}

bool GameState::read_history(const string &path)
{
    // 既可输入已有文件路径，也可只输入 game120801 或 game120801.txt。
    fs::path file(path);
    std::error_code ec;
    if (!file.has_parent_path() && !fs::is_regular_file(file, ec))
    {
        file = fs::path("game_history") / file;
        if (!file.has_extension())
            file += ".txt";
    }
    std::ifstream in(file);
    if (!in)
        return false;

    // 每行先核对字段名，再读取对应的值。
    string tag;
    auto read_field = [&](const string &name, auto &value)
    {
        return (in >> tag) && tag == name && (in >> value);
    };

    int version, player, turn, dice, length;
    string saved_mode, policy;
    if (!read_field("VERSION", version) || version != 1)
        return false;
    if (!read_field("MODE", saved_mode) || (saved_mode != "human" && saved_mode != "ai_agent"))
        return false;
    if (!read_field("AI_LEVEL", policy))
        return false;
    if (policy == "NONE")
        policy.clear();
    if (!read_field("USERSIDE", player) || player < 0 || player > 2)
        return false;
    if (!read_field("SIDE", turn) || (turn != 1 && turn != 2))
        return false;
    if (!read_field("COUNTS", dice) || dice < 0 || dice > 6)
        return false;

    if (!read_field("CHOSEN_ACTION", length) || length < 0 || length > 2)
        return false;
    if (dice == 0 && length != 0)
        return false;
    vector<int> action(length);
    for (int &value : action)
    {
        if (!(in >> value))
            return false;
    }

    int first_id = turn == 1 ? 1 : 7;
    if (length > 0 && (action[0] < first_id || action[0] > first_id + 5))
        return false;
    if (length == 2 && (action[1] < 0 || action[1] > 2))
        return false;

    if (!(in >> tag) || tag != "BOARD")
        return false;
    vector<vector<int>> cells(5, vector<int>(5));
    bool seen[13]{};
    for (auto &row : cells)
    {
        for (int &id : row)
        {
            if (!(in >> id) || id < 0 || id > 12)
                return false;
            if (id != 0 && seen[id])
                return false;
            seen[id] = true;
        }
    }

    // 构造函数已用 find_targetchess 算出候选。落子后的棋盘不能反推落子前的候选。
    GameState loaded(cells, turn, dice, action, saved_mode, policy, player);
    if (length == 1)
    {
        const auto &choices = loaded.valid_chess;
        if (std::find(choices.begin(), choices.end(), action[0]) == choices.end())
            return false;
    }

    // 全部检查通过才替换当前对局。同局再按 s 时覆盖实际读入的文件。
    loaded.save_path = file.string();
    *this = std::move(loaded);
    return true;
}
