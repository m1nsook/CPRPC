#include "presence.hpp"
#include <iostream>
#include <cstdlib>

void check(bool value, const char* message) {
    if (!value) { std::cerr << message << '\n'; std::exit(1); }
}
int main() {
    using namespace cprpc;
    Snapshot s;
    s.phase = Phase::Driving; s.district = "Watson"; s.vehicle = "Caliburn";
    s.level = 60; s.streetCred = 50; s.quest = "Spoiler";
    Privacy p;
    auto r = format(s,p,123);
    check(r && r->details == "Driving Caliburn", "vehicle");
    check(r->state == "Watson | Level 60 | Street Cred 50", "progression / default spoiler protection");
    check(r->startMs == 123, "timestamp");
    p.vehicle = p.district = p.progression = p.timer = false;
    r = format(s,p,123);
    check(r->state.empty() && r->startMs == 0 && r->details == "Driving through Night City", "privacy");
    s.phase = Phase::Pursuit; s.heat = 5;
    check(format(s,p,123)->details == "Evading MaxTac - Heat 5", "heat");
    p.heat = false;
    check(format(s,p,123)->details == "Evading NCPD", "hidden heat");
    p.quest = true; s.phase = Phase::Menu;
    check(format(s,p,123)->state.empty(), "no stale menu data");
    s.phase = Phase::Unknown;
    check(format(s,p,123)->state.empty(), "no unknown gameplay data");
    s.phase = Phase::Driving; p.vehicle = true; s.vehicle = std::string(119,'a') + "\xE2\x82\xAC";
    check(format(s,p,123)->details.size() == 127, "UTF-8 boundary");
    s.phase = Phase::NoPlayer;
    check(format(s,p,123)->state.empty(), "no stale player data");
    check(format(s,p,123)->details == "In menus or loading", "no-player activity");
    s.phase = Phase::Mounted; s.vehicle.clear();
    check(format(s,p,123)->details == "Traveling in a vehicle", "mounted not necessarily driver");
    s.vehicle = "Caliburn";
    check(format(s,p,123)->details == "Traveling in Caliburn", "named passenger vehicle");
    s.phase = Phase::InWorld; s.lifePath = "Corpo"; p.quest = false; p.progression = true;
    check(format(s,p,123)->state == "Level 60 | Street Cred 50 | Corpo", "second line / life path");
    p.progression = false;
    check(format(s,p,123)->state.empty(), "life path follows progression privacy");
    p.enabled = false;
    check(!format(s,p,123), "disabled");
}
