#pragma once

#include "../status/i_status.hpp"
#include <vector>

struct Cell {
    bool isPassable = true;
    int id_unit_ = -1;
    std::vector<IStatus*> cell_statuses_;

    Cell() = default;
    ~Cell();
    Cell(const Cell& other);
    Cell& operator=(const Cell& other);

    void clear_statuses();
};