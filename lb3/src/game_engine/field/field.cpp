#include "field.hpp"

namespace fs = field_specifications;

Field::Field(int height, int width) {
    if (height < fs::kMinSize || height > fs::kMaxSize ||
        width < fs::kMinSize || width > fs::kMaxSize)
    {
        throw std::invalid_argument("Аргументы не должны быть < 20 или > 80!\n");
    }
    height_ = height;
    width_ = width;
    cells_.resize(height_ * width_);
}

int Field::get_height() const {
    return height_;
}

int Field::get_width() const {
    return width_;
}

bool Field::is_valid_coords(int h, int w) const {
    return h >= 0 && h < height_ && w >= 0 && w < width_;
}

void Field::set_passability(int h, int w, bool passable) {
    if (is_valid_coords(h, w)) {
        cells_[h * width_ + w].isPassable = passable;
        if (!passable) {
            cells_[h * width_ + w].clear_statuses();
        }
    }
}

bool Field::is_passable(int h, int w) const {
    if (!is_valid_coords(h, w)) return false;
    return cells_[h * width_ + w].isPassable;
}

bool Field::is_occupied(int h, int w) const {
    if (!is_valid_coords(h, w)) return true;
    return cells_[h * width_ + w].id_unit_ != -1;
}

int Field::get_id_unit(int h, int w) const {
    if (!is_valid_coords(h, w)) {
        throw std::invalid_argument("Координаты клетки за границей поля!\n");
    }
    return cells_[h * width_ + w].id_unit_;
}

std::pair<int, int> Field::get_coords(int id) const {
    auto it = units_coords_.find(id);
    if (it == units_coords_.end()) return {-1, -1};
    return it->second;
}

void Field::add_cell_status(int h, int w, IStatus* status) {
    if (!is_valid_coords(h, w) || !status) {
        delete status;
        return;
    }

    Cell& cell = cells_[h * width_ + w];

    if (cell.isPassable && cell.cell_statuses_.size() < 2) {
        cell.cell_statuses_.push_back(status);
    } else {
        delete status;
    }
}

bool Field::has_cell_status(int h, int w) const {
    if (!is_valid_coords(h, w)) return false;
    return !cells_[h * width_ + w].cell_statuses_.empty();
}

const std::vector<IStatus*>& Field::get_cell_statuses(int h, int w) const {
    static const std::vector<IStatus*> kEmpty;
    if (!is_valid_coords(h, w)) return kEmpty;
    return cells_[h * width_ + w].cell_statuses_;
}

std::vector<IStatus*> Field::trigger_cell_statuses(int h, int w) {
    std::vector<IStatus*> applied;
    if (!is_valid_coords(h, w)) return applied;

    Cell& cell = cells_[h * width_ + w];
    if (cell.cell_statuses_.empty()) return applied;

    for (auto* st : cell.cell_statuses_) {
        applied.push_back(st->clone());
    }

    int remove_idx = std::rand() % cell.cell_statuses_.size();
    delete cell.cell_statuses_[remove_idx];
    cell.cell_statuses_.erase(cell.cell_statuses_.begin() + remove_idx);

    return applied;
}

bool Field::add_unit(int id, int size_h, int size_w, int start_h, int start_w) {
    for (int h = start_h; h < start_h + size_h; ++h) {
        for (int w = start_w; w < start_w + size_w; ++w) {
            if (!is_valid_coords(h, w) || !is_passable(h, w) || is_occupied(h, w)) {
                return false;
            }
        }
    }

    for (int h = start_h; h < start_h + size_h; ++h) {
        for (int w = start_w; w < start_w + size_w; ++w) {
            cells_[h * width_ + w].id_unit_ = id;
        }
    }

    units_coords_[id] = {start_h, start_w};
    return true;
}

bool Field::remove_unit(int id, int size_h, int size_w) {
    auto it = units_coords_.find(id);
    if (it == units_coords_.end()) return false;

    auto [base_h, base_w] = it->second;

    for (int h = base_h; h < base_h + size_h; ++h) {
        for (int w = base_w; w < base_w + size_w; ++w) {
            if (is_valid_coords(h, w) && cells_[h * width_ + w].id_unit_ == id) {
                cells_[h * width_ + w].id_unit_ = -1;
            }
        }
    }

    units_coords_.erase(it);
    return true;
}

bool Field::move_unit(int id, int size_h, int size_w, int to_h, int to_w) {
    auto [from_h, from_w] = get_coords(id);
    if (from_h == -1 && from_w == -1) return false;

    remove_unit(id, size_h, size_w);

    if (!add_unit(id, size_h, size_w, to_h, to_w)) {
        add_unit(id, size_h, size_w, from_h, from_w);
        return false;
    }

    return true;
}