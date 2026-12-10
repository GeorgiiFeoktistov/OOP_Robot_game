#pragma once

#include "action_command.hpp"

class ICommandExecutor {
public:
    virtual ~ICommandExecutor() = default;
    virtual bool execute(ActionCommand& cmd) = 0;
};