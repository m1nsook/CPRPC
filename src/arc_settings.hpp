#pragma once
#include "presence.hpp"
#include <string>
namespace cprpc {
struct ArcSettings { Privacy privacy; std::string status = "standalone"; };
ArcSettings readArcSettings();
void arcLog(const char* severity, const char* message);
}
