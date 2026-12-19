#include "version.hpp"

#ifndef CHESS_VERSION_STRING
#define CHESS_VERSION_STRING "0.1.0"
#endif

namespace chess {

std::string_view version() noexcept { return CHESS_VERSION_STRING; }

}  // namespace chess
