#pragma once

#include "../../vision/local_view/local_view.hpp"
#include "../../action_command.hpp"

class IController {
public:
    virtual ~IController() = default;

    virtual ActionCommand make_decision(const LocalView& view) const = 0;
};