#include "factory_controller.hpp"

ActionCommand FactoryController::make_decision(const LocalView& view) const {
    return {ActionCommandType::kBuildingProcess, view.get_my_id()};
}