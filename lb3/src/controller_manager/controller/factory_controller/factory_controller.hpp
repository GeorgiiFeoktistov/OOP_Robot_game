#pragma once

#include "../controller.hpp"

class FactoryController : public IController {
public:
    ~FactoryController() override = default;

    ActionCommand make_decision(const LocalView& view) const override;
};