#include "cell.hpp"

Cell::~Cell() {
    clear_statuses();
}

Cell::Cell(const Cell& other)
    : isPassable(other.isPassable)
    , id_unit_(other.id_unit_) 
{
    for (auto* st : other.cell_statuses_) {
        cell_statuses_.push_back(st->clone());
    }
}

Cell& Cell::operator=(const Cell& other) {
    if (this != &other) {
        clear_statuses();
        isPassable = other.isPassable;
        id_unit_ = other.id_unit_;
        for (auto* st : other.cell_statuses_) {
            cell_statuses_.push_back(st->clone());
        }
    }
    return *this;
}

void Cell::clear_statuses() {
    for (auto* st : cell_statuses_) {
        delete st;
    }
    cell_statuses_.clear();
}