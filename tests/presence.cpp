#include "presence.hpp"
#include "locale.hpp"
#include <iostream>
#include <cstdlib>
#include <array>
void check(bool value, const char* message) { if (!value) { std::cerr << message << '\n'; std::exit(1); } }
int main() {
 using namespace cprpc;
 Snapshot s; s.phase=Phase::Driving; s.district="Watson"; s.subdistrict="Little China"; s.vehicle="Caliburn"; s.vehicleKind=VehicleKind::Car;
 s.level=60; s.streetCred=50; s.lifePath="Corpo"; s.quest="Spoiler";
 Privacy p;
 auto r=format(s,p,123);
 check(r && r->details=="🚗 Caliburn" && r->state=="🗺️ Watson · Little China", "immersive driving");
 check(r->startMs==123,"timer");
 p.emojis=false;
 check(format(s,p,123)->details=="Caliburn" && format(s,p,123)->state=="Watson · Little China","emoji toggle");
 p.emojis=true; p.vehicleCategory=false;
 check(format(s,p,123)->details=="🚘 Caliburn","category toggle");
 p.vehicleCategory=true; p.subdistrict=false;
 check(format(s,p,123)->state=="🗺️ Watson","subdistrict toggle");
 p.subdistrict=true; p.district=false;
 check(format(s,p,123)->state.empty(),"master location toggle");
 p.district=true; p.activity=false;
 check(format(s,p,123)->details=="🚗 Caliburn","independent vehicle sharing");
 s.phase=Phase::Pursuit; s.heat=5;
 check(format(s,p,123)->details=="🗺️ Watson · Little China" && format(s,p,123)->state.empty(),"activity hides heat");
 p.district=false;
 check(format(s,p,123)->details=="🎮 Playing Cyberpunk 2077","activity and location hidden");
 p=Privacy{}; s.phase=Phase::Driving; s.heat.reset(); p.vehicle=false;
 p.language=localeChoice("Polish");
 check(format(s,p,123)->details=="🚘 Jazda","manual language overrides game");
 p=Privacy{}; s.vehicleKind=VehicleKind::Motorcycle;
 check(format(s,p,123)->details=="🏍️ Caliburn","motorcycle icon");
 s.phase=Phase::InWorld;
 check(format(s,p,123)->details=="💼 Corpo · Level 60","immersive character");
 p.style=Style::Detailed;
 check(format(s,p,123)->state=="💼 Corpo · 📊 Level 60 · ⭐ Street Cred 50","detailed character");
 p.level=false; p.lifePath=false; p.streetCred=false;
 check(format(s,p,123)->state.empty(),"independent privacy");
 p=Privacy{}; p.style=Style::Minimal;
 check(format(s,p,123)->details=="🚶 Exploring" && format(s,p,123)->state.empty(),"minimal");
 s.phase=Phase::Pursuit; s.heat=5; p=Privacy{};
 check(format(s,p,123)->details=="⚠️ MaxTac · ★★★★★" && format(s,p,123)->state=="🗺️ Watson · Little China","stars");
 p.stars=false;
 check(format(s,p,123)->details.find("Wanted level 5")!=std::string::npos,"text");
 p.heat=false; p.district=false;
 check(format(s,p,123)->details=="🚨 Pursuit" && format(s,p,123)->state.empty(),"heat privacy");
 s.phase=Phase::NoPlayer; p=Privacy{};
 check(format(s,p,123)->state.empty(),"no stale player data");
 s.phase=Phase::Mounted; p.vehicle=false;
 check(format(s,p,123)->details=="🚘 Traveling","unknown driver is not a passenger");
 s.passengerConfirmed=true;
 check(format(s,p,123)->details=="🚕 Passenger","confirmed passenger");
 p.vehicle=true; s.vehicle=std::string(125,'a')+"\xE2\x82\xAC";
 check(format(s,p,123)->details=="🏍️ "+std::string(30,'a')+"…","compact ellipsis");
 s.vehicle=std::string(30,'a')+"e\xCC\x81"+" extra";
 check(format(s,p,123)->details=="🏍️ "+std::string(30,'a')+"…","combining boundary");
 s.vehicle=std::string(29,'a')+"👩‍💻 more";
 check(format(s,p,123)->details=="🏍️ "+std::string(29,'a')+"…","emoji sequence boundary");
 s.vehicle="한글한글한글한글한글한글한글한글한글한글";
 check(format(s,p,123)->details=="🏍️ 한글한글한글한글한글한글한글한…","wide text budget");
 p.style=Style::Detailed; s.vehicle=std::string(119,'a')+"\xE2\x82\xAC";
 check(format(s,p,123)->state.size()==127,"detailed UTF-8 boundary");
 p.vehicle=false; p.district=false; p.timer=false; p.progression=false;
 check(format(s,p,123)->state.empty() && format(s,p,123)->startMs==0,"visibility");
 p=Privacy{}; s.phase=Phase::Driving; s.vehicle="Caliburn"; s.vehicleKind=VehicleKind::Car; s.radio="98.7 Body Heat Radio"; s.track="Night City";
 check(format(s,p,123)->details=="📻 Night City" && format(s,p,123)->state=="🗺️ Watson · Little China","radio before vehicle");
 p.track=false; check(format(s,p,123)->details=="📻 98.7 Body Heat Radio","track privacy");
 p.radio=false; check(format(s,p,123)->details=="🚗 Caliburn","radio privacy");
 p.style=Style::Detailed; p.radio=true; p.track=true;
 check(format(s,p,123)->state.starts_with("🚗 Caliburn · 📻 98.7 Body Heat Radio · 🎵 Night City"),"detailed extras");
 p=Privacy{}; p.radio=false; s.phase=Phase::InWorld; p.quest=true;
 check(format(s,p,123)->details=="🎯 Spoiler","quest opt in");
 p.quest=false; check(format(s,p,123)->details=="💼 Corpo · Level 60","quest privacy");
 p.lifePath=false; p.level=false;
 check(format(s,p,123)->details=="🚶 Exploring","free roam fallback");
 s.phase=Phase::Pursuit; s.heat=5; p.radio=true; p.quest=true;
 check(format(s,p,123)->details=="⚠️ MaxTac · ★★★★★" && format(s,p,123)->state=="🗺️ Watson · Little China","pursuit priority");
 s.phase=Phase::Combat; check(format(s,p,123)->details=="🔫 Conflict","combat priority");
 s.phase=Phase::NoPlayer; check(format(s,p,123)->state.empty(),"no stale radio or quest");
 p.enabled=false; check(!format(s,p,123),"disabled");
 p=Privacy{}; s.phase=Phase::Combat; s.locale="ko-kr";
 check(format(s,p,123)->details.starts_with("🔫 전투 중"),"Korean");
 s.locale="pl-pl"; check(format(s,p,123)->details.starts_with("🔫 Walka"),"Polish");
 s.locale="unknown"; check(format(s,p,123)->details.starts_with("🔫 Conflict"),"English fallback");
 check(localeChoice("Automatic").empty() && localeChoice("invalid").empty(),"automatic and invalid choices");
 check(localeChoice("English")=="en-us","choice en-us");
 check(localeChoice("Polish")=="pl-pl","choice pl-pl");
 check(localeChoice("Korean")=="ko-kr","choice ko-kr");
 check(localeChoice("Japanese")=="ja-jp","choice ja-jp");
 check(localeChoice("German")=="de-de","choice de-de");
 check(localeChoice("French")=="fr-fr","choice fr-fr");
 check(localeChoice("Italian")=="it-it","choice it-it");
 check(localeChoice("Spanish (Spain)")=="es-es","choice es-es");
 check(localeChoice("Spanish (Latin America)")=="es-mx","choice es-mx");
 check(localeChoice("Portuguese (Brazil)")=="pt-br","choice pt-br");
 check(localeChoice("Russian")=="ru-ru","choice ru-ru");
 check(localeChoice("Ukrainian")=="uk-ua","choice uk-ua");
 check(localeChoice("Czech")=="cs-cz","choice cs-cz");
 check(localeChoice("Hungarian")=="hu-hu","choice hu-hu");
 check(localeChoice("Turkish")=="tr-tr","choice tr-tr");
 check(localeChoice("Arabic")=="ar-ar","choice ar-ar");
 check(localeChoice("Chinese (Simplified)")=="zh-cn","choice zh-cn");
 check(localeChoice("Chinese (Traditional)")=="zh-tw","choice zh-tw");
 check(localeChoice("Thai")=="th-th","choice th-th");
 constexpr std::array locales{"en-us","pl-pl","ko-kr","de-de","fr-fr","it-it","es-es","es-mx","pt-br","ru-ru","uk-ua","cs-cz","hu-hu","tr-tr","ar-ar","ja-jp","zh-cn","zh-tw","th-th"};
 for(auto locale:locales) {
    check(normalizeLocale(locale)==locale,"supported locale");
    for(size_t i=0;i<static_cast<size_t>(Label::Count);++i)
        check(!localized(locale,static_cast<Label>(i)).empty(),"complete catalog");
 }
 check(settingsLocale(R"([{"group_name":"/language","options":[{"name":"VoiceOver","value":"en-us"},{"name":"Subtitles","value":"ko-kr"},{"name":"OnScreen","value":"pl-pl"}]}])")=="ko-kr","subtitle preference");
 check(settingsLocale(R"([{"group_name":"/language","options":[{"name":"Subtitles","value":"unknown"},{"name":"OnScreen","value":"pl-pl"}]}])")=="pl-pl","interface fallback");
 check(settingsLocale(R"([{"group_name":"/audio/subtitles","options":[{"name":"Subtitles","value":"ko-kr"}]}])").empty(),"unrelated group ignored");
 check(normalizeLocale("ES-419")=="es-mx" && normalizeLocale("AR-SA")=="ar-ar","locale aliases");
}
