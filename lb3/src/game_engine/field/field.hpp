#pragma once

#include "cell.hpp"

#include <unordered_map>
#include <vector>
#include <stdexcept>
#include <random>

namespace field_specifications {
    inline constexpr int kMinSize = 20;
    inline constexpr int kMaxSize = 80;
}

class Field {
private:
    std::vector<Cell> cells_;
    std::unordered_map<int, std::pair<int, int>> units_coords_;
    int height_;
    int width_;

public:
    explicit Field(int height, int width);
    int get_height() const;
    int get_width() const;
    bool is_valid_coords(int h, int w) const;

    void set_passability(int h, int w, bool passable);
    bool is_passable(int h, int w) const;
    bool is_occupied(int h, int w) const;
    int get_id_unit(int h, int w) const;
    std::pair<int, int> get_coords(int id) const;

    void add_cell_status(int h, int w, IStatus* status);
    bool has_cell_status(int h, int w) const;
    const std::vector<IStatus*>& get_cell_statuses(int h, int w) const;
    std::vector<IStatus*> trigger_cell_statuses(int h, int w);

    bool add_unit(int id, int size_h, int size_w, int start_h, int start_w);
    bool remove_unit(int id, int size_h, int size_w);
    bool move_unit(int id, int size_h, int size_w, int to_h, int to_w);
};