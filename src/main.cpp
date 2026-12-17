#include "make_game.h"
#include "render.h"
#include "ai_interface.h"
#include <cctype>
#include <filesystem>
using std::to_string;

namespace
{
    // 开局可直接输入存档名或路径。只有新游戏需要重新选择模式。
    bool start_game(GameState &game, Rendering &ui)
    {
        string message;
        while (true)
        {
            ui.show_prompts({"1: New game", "Load: enter save name or path", "q: Quit", message});
            string input = ui.read_line("> ");
            if (input == "q")
                return false;
            if (input == "1")
                break;
            if (input == "s")
                message = "No game to save.";
            else if (!input.empty() && game.read_history(input))
            {
                ui.printboard(game);
                return true;
            }
            else
                message = "Cannot load save. Try again.";
        }

        ui.show_prompts({"Choose human or ai_agent.", "q: Quit"});
        while (true)
        {
            string mode = ui.read_line("Opponent: ");
            if (mode == "q")
                return false;
            if (mode == "human" || mode == "ai_agent")
            {
                game.mode = mode;
                return true;
            }
            ui.show_prompts({mode == "s" ? "No game to save." : "Invalid mode.",
                             "Choose human or ai_agent.", "q: Quit"});
        }
    }

    string menu_label(string name)
    {
        if (name == "safemax_random")
            return "SafeMax";
        name[0] = std::toupper(static_cast<unsigned char>(name[0]));
        return name;
    }

    // 两级菜单均可输入序号或名称。返回选项下标，-1 退出，-2 返回上一级。
    int read_ai_menu(Rendering &ui, const string &title, const vector<string> &options,
                     bool can_back, const string &message = "")
    {
        vector<string> lines{title};
        // 提示区共 7 行，标题、快捷键和报错占 3 行。选项超过 4 个时按行排成两列。
        const bool two_columns = options.size() > 4;
        for (size_t i = 0; i < options.size(); ++i)
        {
            const string option = to_string(i + 1) + ": " + menu_label(options[i]);
            if (two_columns && i % 2 == 1)
            {
                lines.back().resize(16, ' ');
                lines.back() += option;
            }
            else
                lines.push_back(option);
        }
        lines.push_back(can_back ? "b: Back   q: Quit" : "q: Quit");
        lines.push_back(message);
        while (true)
        {
            ui.show_prompts(lines);
            string input = ui.read_line("Option or name: ");
            for (char &c : input)
                c = std::tolower(static_cast<unsigned char>(c));
            if (input == "q")
                return -1;
            if (can_back && input == "b")
                return -2;
            if (input == "safemax")
                input = "safemax_random";
            for (size_t i = 0; i < options.size(); ++i)
                if (input == to_string(i + 1) || input == options[i])
                    return i;
            lines.back() = input == "s" ? "No game to save." : "Invalid option. Try again.";
        }
    }

    // 人机存档优先沿用原策略。新局和策略已失效的存档共用选择流程。
    unique_ptr<Policy> choose_ai(GameState &game, Rendering &ui)
    {
        game.ai_level = Policy::canonical_name(game.ai_level);
        auto ai = Policy::create_policy(game.ai_level);
        const auto &algorithms = Policy::list_algorithms();
        vector<string> names;
        for (const auto &algorithm : algorithms)
            names.push_back(algorithm.name);

        while (!ai)
        {
            int index = read_ai_menu(ui, "Select AI Algorithm", names, false,
                                     game.ai_level.empty() ? "" : "Saved policy unavailable.");
            if (index == -1)
                return nullptr;
            const auto &algorithm = algorithms[index];
            string name = algorithm.name;
            if (!algorithm.styles.empty())
            {
                int style = read_ai_menu(ui, "Select " + menu_label(name) + " Style", algorithm.styles, true);
                if (style == -1)
                    return nullptr;
                if (style == -2)
                    continue;
                name = algorithm.styles[style];
            }
            game.ai_level = name;
            ai = Policy::create_policy(game.ai_level);
        }
        if (game.userside == 0)
            game.assign_userside();
        return ai;
    }

    // 选子、选方向和终局共用。返回下标，-1 表示退出。保存或输错后留在当前选择。
    int read_choice(GameState &game, Rendering &ui, vector<string> lines, const vector<string> &options)
    {
        for (size_t i = 0; i < options.size(); ++i)
            lines.push_back(to_string(i + 1) + ": " + options[i]);

        lines.push_back(""); // 最后一行留给保存结果或错误提示。
        while (true)
        {
            ui.show_prompts(lines);
            string input = ui.read_line("Option (s save, q quit): ");
            if (input == "q")
                return -1;
            if (input == "s")
            {
                if (game.write_history())
                    lines.back() = "Saved as " + std::filesystem::path(game.save_path).stem().string();
                else
                    lines.back() = "Save failed.";
                continue;
            }

            for (size_t i = 0; i < options.size(); ++i)
            {
                if (input == to_string(i + 1))
                    return i;
            }
            lines.back() = "Invalid option. Try again.";
        }
    }

    bool human_turn(GameState &game, Rendering &ui, const string &last_ai_msg)
    {
        string side_line = game.side == 1 ? "side: red" : "side: blue";
        if (game.mode != "human")
            side_line += " (YOU)";
        if (!last_ai_msg.empty())
            side_line += "  [" + last_ai_msg + "]";

        vector<string> lines{side_line, "dice counts: " + to_string(game.counts)};
        // 读档时若已选好棋子，直接继续选方向。
        if (game.chosen_action.empty())
        {
            vector<int> moveable = game.find_targetchess(game.counts);
            game.build_action_space();
            vector<string> pieces;
            for (int id : moveable)
                pieces.push_back(game.chess_index_map[id]);

            lines.push_back("Choose a piece:");
            int index = read_choice(game, ui, lines, pieces);
            if (index == -1)
                return false;
            game.chosen_action = {moveable[index]};
            lines.pop_back();
        }

        int chosenchess = game.chosen_action[0];
        vector<int> valid_move = game.find_valid_move(chosenchess);
        const auto &names = game.side == 1 ? game.red_available_move : game.blue_available_move;
        vector<string> directions;
        for (int move : valid_move)
            directions.push_back(names[move]);

        lines.push_back("Move " + game.chess_index_map[chosenchess] + ":");
        int index = read_choice(game, ui, lines, directions);
        if (index == -1)
            return false;

        int chosenmove = valid_move[index];
        game.chosen_action = {chosenchess, chosenmove};
        game.update_move(chosenchess, chosenmove);
        ui.printboard(game);
        return true;
    }

    string ai_turn(GameState &game, Rendering &ui, Policy &ai)
    {
        game.find_targetchess(game.counts);
        game.build_action_space();
        game.chosen_action = ai.choose(game.action_space, game.cells(), game.side);
        int chosenchess = game.chosen_action[0];
        int chosenmove = game.chosen_action[1];
        string move_name = (game.side == 1) ? game.red_available_move[chosenmove] : game.blue_available_move[chosenmove];

        game.update_move(chosenchess, chosenmove);
        ui.printboard(game);

        string summary = "last AI: dice " + to_string(game.counts) + ", " + game.chess_index_map[chosenchess] + " -> " + move_name;
        ui.show_prompts({summary});
        return summary;
    }
}

int main()
{
    GameState game;
    Rendering ui;
    game.reset();
    ui.printboard(game);
    if (!start_game(game, ui))
        return 0;

    unique_ptr<Policy> ai;
    if (game.mode == "ai_agent")
    {
        ai = choose_ai(game, ui);
        if (!ai)
            return 0;
    }

    string last_ai_msg;
    while (true)
    {
        int winner = game.judge_win();
        if (winner != 0)
        {
            vector<string> lines{"GAME OVER", winner == 1 ? "RED WINS" : "BLUE WINS"};
            if (!last_ai_msg.empty())
                lines.push_back(last_ai_msg);
            if (read_choice(game, ui, lines, {"Play again", "Quit"}) != 0)
                break;

            game.reset();
            if (game.mode == "ai_agent")
                game.assign_userside();
            last_ai_msg.clear();
            ui.printboard(game);
            continue;
        }

        // 只有新回合才换方和掷骰。半回合读档保留原行动方、骰点和已选棋子。
        if (!game.turn_pending())
        {
            game.proceed();
            game.chosen_action.clear();
            game.rolldice();
        }

        if (game.mode == "human" || game.side == game.userside)
        {
            if (!human_turn(game, ui, last_ai_msg))
                break;
        }
        else
        {
            last_ai_msg = ai_turn(game, ui, *ai);
        }
    }
}
