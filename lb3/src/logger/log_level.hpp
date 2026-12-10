#pragma once

enum class LogLevel : unsigned int {
    kNone         = 0,
    kProgramInfo  = 1 << 0,
    kGameInfo     = 1 << 1,
    kProgramError = 1 << 2,
    kGameError    = 1 << 3,
    kAll          = kProgramInfo | kGameInfo | kProgramError | kGameError
};