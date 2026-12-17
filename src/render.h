#pragma once

#include <curses.h>
#include <optional>
#include <string>
#include <vector>

class GameState;

class Rendering
{
public:
    Rendering();
    ~Rendering();
    Rendering(const Rendering &) = delete;
    Rendering &operator=(const Rendering &) = delete;

    void printboard(const GameState &game);
    void show_prompts(const std::vector<std::string> &lines);
    std::string read_line(const std::string &label);

private:
    WINDOW *board_window{};
    WINDOW *prompt_window{};
    WINDOW *input_window{};
    bool color{};
};
