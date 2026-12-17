#include "render.h"
#include "make_game.h"
#include <algorithm>
#include <clocale>
#include <stdexcept>

namespace
{
    constexpr int board_height = 14;
    constexpr int prompt_height = 7; // 当前最多：行动方、骰点、棋子、说明、三个方向。
    constexpr int input_row = board_height + prompt_height;
    constexpr int minimum_height = input_row + 1;
}

Rendering::Rendering()
{
    std::setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    if (LINES < minimum_height || COLS < 32)
    {
        endwin();
        throw std::runtime_error("请将终端放大到至少 32 列、" +
                                 std::to_string(minimum_height) + " 行后重试");
    }
    color = has_colors() && start_color() == OK && init_pair(1, COLOR_WHITE, COLOR_RED) == OK && init_pair(2, COLOR_WHITE, COLOR_BLUE) == OK;
    board_window = newwin(board_height, COLS, 0, 0);
    prompt_window = newwin(prompt_height, COLS, board_height, 0);
    input_window = newwin(1, COLS, input_row, 0);
    if (!board_window || !prompt_window || !input_window)
    {
        if (board_window)
            delwin(board_window);
        if (prompt_window)
            delwin(prompt_window);
        if (input_window)
            delwin(input_window);
        endwin();
        throw std::runtime_error("终端窗口创建失败");
    }
    scrollok(prompt_window, TRUE);
}

Rendering::~Rendering()
{
    delwin(input_window);
    delwin(prompt_window);
    delwin(board_window);
    endwin();
}

// [复审 通过] 通过 cells() 读取当前棋盘，只清理棋盘窗口；update_move 后调用即可同步画面。
void Rendering::printboard(const GameState &game)
{
    const auto &board = game.cells();
    WINDOW *w = board_window;
    werase(w);
    mvwaddstr(w, 0, 0, "爱因斯坦棋");
    if (board.size() == 5 && std::all_of(board.begin(), board.end(),
                                         [](const auto &row)
                                         { return row.size() == 5; }))
    {
        mvwaddstr(w, 2, 0, "y/x    1    2    3    4    5");
        mvwaddstr(w, 3, 4, "┌────┬────┬────┬────┬────┐");
        for (int y = 0; y < 5; ++y)
        {
            int line = 4 + 2 * y;
            mvwprintw(w, line, 1, "%d", y + 1);
            mvwaddstr(w, line, 4, "│    │    │    │    │    │");
            for (int x = 0; x < 5; ++x)
            {
                int id = board[y][x];
                if (id == 0)
                    continue;
                bool red = id <= 6;
                wattrset(w, A_BOLD | (color ? COLOR_PAIR(red ? 1 : 2) : 0));
                mvwprintw(w, line, 5 + 5 * x, " %c%d ", red ? 'R' : 'B', red ? id : id - 6);
                wattrset(w, A_NORMAL);
            }
            if (y < 4)
                mvwaddstr(w, line + 1, 4, "├────┼────┼────┼────┼────┤");
        }
        mvwaddstr(w, 13, 4, "└────┴────┴────┴────┴────┘");
    }
    wrefresh(w);
}

// [复审 通过] 每次替换整组提示，不保存历史；main 的 incremental_display 负责组合需要保留的信息。
void Rendering::show_prompts(const std::vector<std::string> &lines)
{
    werase(prompt_window);
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        if (i)
            waddch(prompt_window, '\n');
        waddstr(prompt_window, lines[i].c_str());
    }
    wrefresh(prompt_window);
}
// [复审 R1 已解决] 已与头文件统一返回 string，正常尺寸窗口下可显示提示、回显输入并在回车后返回。
std::string Rendering::read_line(const std::string &label)
{
    werase(input_window);
    waddstr(input_window, label.c_str());
    wrefresh(input_window);

    char buffer[128]{};
    const int space = getmaxx(input_window) - getcurx(input_window) - 1;

    echo();
    // [复审 W3 可简化] 输入文字写入 buffer；result 是读取状态，暂不处理失败时可不保存这个返回值。
    int result = wgetnstr(input_window, buffer, std::min(space, 127));
    noecho();

    return std::string(buffer);
}
