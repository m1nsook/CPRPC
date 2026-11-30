#pragma once
#include "presence.hpp"
namespace cprpc {
struct GameSample {
    Snapshot snapshot;
    std::string diagnostic;
};
// Call only from the RED4ext Running callback, never a worker thread.
GameSample readGame();
}
