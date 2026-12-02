#include "locale.hpp"
#include <cctype>
namespace cprpc {
namespace {
using Words = std::array<std::string_view, static_cast<size_t>(Label::Count)>;
struct Locale { std::string_view name; Words words; };
constexpr Locale catalog[] = {
    {"en-us", {"Main menu", "Loading", "Menus or loading", "Playing Cyberpunk 2077", "Exploring", "Driving", "Passenger", "Conflict", "Pursuit", "MaxTac", "Night City", "Corpo", "Streetkid", "Nomad", "Level", "Street Cred", "Wanted level", "Traveling"}},
    {"pl-pl", {"Menu główne", "Wczytywanie", "Menu lub wczytywanie", "Gra w Cyberpunk 2077", "Eksploracja", "Jazda", "Pasażer", "Walka", "Pościg", "MaxTac", "Night City", "Korporat", "Dziecko ulicy", "Nomada", "Poziom", "Reputacja", "Poziom pościgu", "Podróż"}},
    {"ko-kr", {"메인 메뉴", "로딩 중", "메뉴 또는 로딩 중", "사이버펑크 2077 플레이 중", "탐험 중", "운전 중", "동승 중", "전투 중", "추격 중", "맥스택", "나이트 시티", "기업", "부랑아", "노마드", "레벨", "길거리 평판", "수배 레벨", "이동 중"}},
    {"de-de", {"Hauptmenü", "Laden", "Menü oder Ladevorgang", "Spielt Cyberpunk 2077", "Erkundung", "Am Steuer", "Mitfahren", "Kampf", "Verfolgung", "MaxTac", "Night City", "Konzerner", "Streetkid", "Nomade", "Stufe", "Street Cred", "Fahndungsstufe", "Unterwegs"}},
    {"fr-fr", {"Menu principal", "Chargement", "Menu ou chargement", "Joue à Cyberpunk 2077", "Exploration", "Conduite", "Passager", "Combat", "Poursuite", "MaxTac", "Night City", "Corpo", "Gosse des rues", "Nomade", "Niveau", "Réputation", "Niveau de recherche", "En déplacement"}},
    {"it-it", {"Menu principale", "Caricamento", "Menu o caricamento", "Gioca a Cyberpunk 2077", "Esplorazione", "Alla guida", "Passeggero", "Combattimento", "Inseguimento", "MaxTac", "Night City", "Corporativo", "Vita di strada", "Nomade", "Livello", "Reputazione", "Livello di ricercato", "In viaggio"}},
    {"es-es", {"Menú principal", "Cargando", "Menús o carga", "Jugando a Cyberpunk 2077", "Exploración", "Conduciendo", "Pasajero", "Combate", "Persecución", "MaxTac", "Night City", "Corpo", "Buscavidas", "Nómada", "Nivel", "Reputación", "Nivel de búsqueda", "Viajando"}},
    {"es-mx", {"Menú principal", "Cargando", "Menús o carga", "Jugando Cyberpunk 2077", "Exploración", "Conduciendo", "Pasajero", "Combate", "Persecución", "MaxTac", "Night City", "Corpo", "Chico de la calle", "Nómada", "Nivel", "Reputación", "Nivel de búsqueda", "Viajando"}},
    {"pt-br", {"Menu principal", "Carregando", "Menus ou carregamento", "Jogando Cyberpunk 2077", "Explorando", "Dirigindo", "Passageiro", "Combate", "Perseguição", "MaxTac", "Night City", "Corporativo", "Marginal", "Nômade", "Nível", "Credibilidade", "Nível de procurado", "Viajando"}},
    {"ru-ru", {"Главное меню", "Загрузка", "Меню или загрузка", "Играет в Cyberpunk 2077", "Исследование", "За рулём", "Пассажир", "Бой", "Погоня", "Макс-Так", "Найт-Сити", "Корпорат", "Дитя улиц", "Кочевник", "Уровень", "Репутация", "Уровень розыска", "В пути"}},
    {"uk-ua", {"Головне меню", "Завантаження", "Меню або завантаження", "Грає в Cyberpunk 2077", "Дослідження", "За кермом", "Пасажир", "Бій", "Переслідування", "МаксТак", "Найт-Сіті", "Корпорат", "Дитя вулиць", "Кочівник", "Рівень", "Репутація", "Рівень розшуку", "У дорозі"}},
    {"cs-cz", {"Hlavní nabídka", "Načítání", "Nabídka nebo načítání", "Hraje Cyberpunk 2077", "Průzkum", "Řízení", "Spolujezdec", "Boj", "Pronásledování", "MaxTac", "Night City", "Korporát", "Dítě ulice", "Nomád", "Úroveň", "Reputace", "Úroveň hledanosti", "Na cestě"}},
    {"hu-hu", {"Főmenü", "Betöltés", "Menü vagy betöltés", "Cyberpunk 2077 játéka", "Felfedezés", "Vezetés", "Utas", "Harc", "Üldözés", "MaxTac", "Night City", "Céges", "Utcakölyök", "Nomád", "Szint", "Hírnév", "Körözési szint", "Úton"}},
    {"tr-tr", {"Ana menü", "Yükleniyor", "Menü veya yükleme", "Cyberpunk 2077 oynuyor", "Keşif", "Araç kullanıyor", "Yolcu", "Çatışma", "Kovalamaca", "MaxTac", "Night City", "Şirketçi", "Sokak çocuğu", "Göçebe", "Seviye", "Sokak itibarı", "Aranma seviyesi", "Yolda"}},
    {"ar-ar", {"القائمة الرئيسية", "جارٍ التحميل", "القوائم أو التحميل", "يلعب Cyberpunk 2077", "استكشاف", "قيادة", "راكب", "قتال", "مطاردة", "MaxTac", "نايت سيتي", "موظف شركة", "ابن الشارع", "رحّال", "المستوى", "السمعة", "مستوى المطاردة", "في الطريق"}},
    {"ja-jp", {"メインメニュー", "ロード中", "メニューまたはロード中", "サイバーパンク2077をプレイ中", "探索中", "運転中", "同乗中", "戦闘中", "追跡中", "マックスタック", "ナイトシティ", "コーポレート", "ストリートキッド", "ノーマッド", "レベル", "クレド", "手配レベル", "移動中"}},
    {"zh-cn", {"主菜单", "加载中", "菜单或加载中", "正在游玩赛博朋克2077", "探索中", "驾驶中", "乘客", "战斗中", "追捕中", "暴恐机动队", "夜之城", "公司员工", "街头小子", "流浪者", "等级", "街头声望", "通缉等级", "移动中"}},
    {"zh-tw", {"主選單", "載入中", "選單或載入中", "正在遊玩電馭叛客2077", "探索中", "駕駛中", "乘客", "戰鬥中", "追捕中", "暴恐機動隊", "夜城", "企業員工", "街頭小子", "遊牧民", "等級", "街頭聲望", "通緝等級", "移動中"}},
    {"th-th", {"เมนูหลัก", "กำลังโหลด", "เมนูหรือกำลังโหลด", "กำลังเล่น Cyberpunk 2077", "สำรวจ", "ขับรถ", "ผู้โดยสาร", "ต่อสู้", "ถูกไล่ล่า", "MaxTac", "ไนต์ซิตี้", "พนักงานบริษัท", "เด็กข้างถนน", "โนแมด", "เลเวล", "ชื่อเสียงบนท้องถนน", "ระดับการตามล่า", "กำลังเดินทาง"}},
};
static_assert(std::size(catalog) == 19);
// The game writes flat option objects with quoted ASCII names and locale values.
// Never use default_value, VoiceOver or Platform as the selected text language.
std::string_view field(std::string_view object, std::string_view key) {
    std::string token = "\"" + std::string(key) + "\"";
    auto pos = object.find(token);
    if (pos == std::string_view::npos) return {};
    pos += token.size();
    while (pos < object.size() && std::isspace(static_cast<unsigned char>(object[pos]))) ++pos;
    if (pos == object.size() || object[pos++] != ':') return {};
    while (pos < object.size() && std::isspace(static_cast<unsigned char>(object[pos]))) ++pos;
    if (pos == object.size() || object[pos++] != '"') return {};
    auto end = object.find('"', pos);
    if (end == std::string_view::npos) return {};
    return object.substr(pos, end-pos);
}
}
std::string normalizeLocale(std::string_view locale) {
    std::string code(locale);
    for (auto& ch : code) {
        if (ch == '_') ch = '-';
        else if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    if (code == "es-419" || code == "es-la" || code == "es-us") code = "es-mx";
    if (code == "ar-sa" || code == "ar-ae") code = "ar-ar";
    if (code == "zh-hans") code = "zh-cn";
    if (code == "zh-hant" || code == "zh-hk") code = "zh-tw";
    for (const auto& entry : catalog)
        if (code == entry.name || (code.size() == 2 && entry.name.substr(0, 2) == code)) return std::string(entry.name);
    return {};
}
std::string localeChoice(std::string_view choice) {
    if (choice == "English") return "en-us";
    if (choice == "Polish") return "pl-pl";
    if (choice == "Korean") return "ko-kr";
    if (choice == "Japanese") return "ja-jp";
    if (choice == "German") return "de-de";
    if (choice == "French") return "fr-fr";
    if (choice == "Italian") return "it-it";
    if (choice == "Spanish (Spain)") return "es-es";
    if (choice == "Spanish (Latin America)") return "es-mx";
    if (choice == "Portuguese (Brazil)") return "pt-br";
    if (choice == "Russian") return "ru-ru";
    if (choice == "Ukrainian") return "uk-ua";
    if (choice == "Czech") return "cs-cz";
    if (choice == "Hungarian") return "hu-hu";
    if (choice == "Turkish") return "tr-tr";
    if (choice == "Arabic") return "ar-ar";
    if (choice == "Chinese (Simplified)") return "zh-cn";
    if (choice == "Chinese (Traditional)") return "zh-tw";
    if (choice == "Thai") return "th-th";
    return {}; // Automatic, absent or invalid choice
}
std::string_view localized(std::string_view locale, Label label) {
    auto code = normalizeLocale(locale);
    auto index = static_cast<size_t>(label);
    if (index >= static_cast<size_t>(Label::Count)) return {};
    for (const auto& entry : catalog) if (entry.name == code) return entry.words[index];
    return catalog[0].words[index];
}
std::string settingsLocale(std::string_view json) {
    constexpr std::string_view marker = "\"group_name\"";
    size_t pos = 0;
    while ((pos = json.find(marker, pos)) != std::string_view::npos) {
        auto next = json.find(marker, pos + marker.size());
        auto group = json.substr(pos, next == std::string_view::npos ? next : next - pos);
        if (field(group, "group_name") == "/language") {
            std::string subtitles, interface;
            size_t start = 0;
            while ((start = group.find('{', start)) != std::string_view::npos) {
                auto end = group.find('}', start+1);
                if (end == std::string_view::npos) break;
                auto object = group.substr(start, end-start+1);
                auto name = field(object, "name");
                if (name == "Subtitles") subtitles = normalizeLocale(field(object, "value"));
                else if (name == "OnScreen") interface = normalizeLocale(field(object, "value"));
                start = end+1;
            }
            return subtitles.empty() ? interface : subtitles;
        }
        if (next == std::string_view::npos) break;
        pos = next;
    }
    return {};
}
}
