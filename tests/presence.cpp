#include "presence.hpp"
#include <iostream>
#include <cstdlib>
void check(bool value, const char* message) { if (!value) { std::cerr << message << '\n'; std::exit(1); } }
int main() {
 using namespace cprpc;
 Snapshot s; s.phase=Phase::Driving; s.district="Watson"; s.vehicle="Caliburn";
 s.level=60; s.streetCred=50; s.lifePath="Corpo"; s.quest="Spoiler";
 Privacy p;
 auto r=format(s,p,123);
 check(r && r->details=="Cruising through Watson" && r->state=="Caliburn", "immersive driving");
 check(r->startMs==123,"timer");
 s.phase=Phase::InWorld;
 check(format(s,p,123)->state=="Corpo · Level 60","immersive character");
 p.style=Style::Detailed;
 check(format(s,p,123)->state=="Corpo · Level 60 · Street Cred 50","detailed character");
 p.level=false; p.lifePath=false; p.streetCred=false;
 check(format(s,p,123)->state.empty(),"independent privacy");
 p=Privacy{}; p.style=Style::Minimal;
 check(format(s,p,123)->details=="Exploring Night City" && format(s,p,123)->state.empty(),"minimal");
 s.phase=Phase::Pursuit; s.heat=5; p=Privacy{};
 check(format(s,p,123)->details=="Surviving MaxTac" && format(s,p,123)->state=="★★★★★ · Watson","stars");
 p.stars=false;
 check(format(s,p,123)->state=="Wanted level 5 · Watson","text");
 p.heat=false; p.district=false;
 check(format(s,p,123)->details=="Wanted by NCPD" && format(s,p,123)->state.empty(),"heat privacy");
 s.phase=Phase::NoPlayer; p=Privacy{};
 check(format(s,p,123)->state.empty(),"no stale player data");
 s.phase=Phase::Mounted; s.vehicle=std::string(127,'a')+"\xE2\x82\xAC";
 check(format(s,p,123)->state.size()==127,"utf8 boundary");
 p.vehicle=false; p.district=false; p.timer=false;
 check(format(s,p,123)->state.empty() && format(s,p,123)->startMs==0,"visibility");
 p=Privacy{}; s.phase=Phase::Driving; s.vehicle="Caliburn"; s.radio="98.7 Body Heat Radio"; s.track="Night City";
 check(format(s,p,123)->state=="Caliburn · 98.7 Body Heat Radio · Night City","vehicle radio");
 p.track=false; check(format(s,p,123)->state=="Caliburn · 98.7 Body Heat Radio","track privacy");
 p.radio=false; check(format(s,p,123)->state=="Caliburn","radio privacy");
 s.phase=Phase::InWorld; p.quest=true;
 check(format(s,p,123)->state=="Spoiler","quest opt in");
 p.quest=false; check(format(s,p,123)->state=="Corpo · Level 60","quest privacy");
 s.phase=Phase::Pursuit; p.radio=true; p.quest=true;
 check(format(s,p,123)->state=="★★★★★ · Watson","pursuit priority");
 s.phase=Phase::NoPlayer; check(format(s,p,123)->state.empty(),"no stale radio or quest");
 p.enabled=false; check(!format(s,p,123),"disabled");
}
