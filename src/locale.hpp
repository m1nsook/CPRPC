#pragma once
#include <array>
#include <string>
#include <string_view>
namespace cprpc {
enum class Label { Menu, Loading, NoPlayer, Playing, Exploring, Driving, Passenger, Conflict, Pursuit, MaxTac, NightCity, Corpo, Streetkid, Nomad, Level, Cred, Wanted, Traveling, Count };
std::string_view localized(std::string_view locale, Label label);
std::string normalizeLocale(std::string_view locale);
std::string localeChoice(std::string_view choice);
// Reads the saved /language group, preferring Subtitles over OnScreen.
std::string settingsLocale(std::string_view json);
}
