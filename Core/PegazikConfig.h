// Pegazik: PPSSPP wbudowany w aplikację Pegazik (https://github.com/xivaar/ppsspp, gałąź pegazik-build).
// Cały kod ustawień Pegazika jest tutaj, żeby zmiany w Core/Config.cpp były jak najmniejsze
// i żeby łatwiej było przenosić je na nowe wersje PPSSPP.

#pragma once

class IniFile;
class Path;
struct Config;

namespace Pegazik {

// Większe przyciski dotykowe niż w PPSSPP (tam 1.15) i odstępy rosnące razem z nimi.
constexpr float kTouchScale = 1.45f;
constexpr float kActionSpacing = 1.3f;
constexpr float kDpadSpacing = 1.25f;

// Wywoływane na końcu Config::Load. Czyta pliki, które aplikacja Pegazik zapisuje przed startem gry
// (w katalogu danych wewnętrznych):
//   pegazik_touch.txt   – wielkość przycisków dotykowych,
//   pegazik_ppsspp.txt  – paczka ustawień z menu Pegazika (seq=N, Sekcja.Klucz=wartość; stosowana raz),
//   pegazik_net.txt     – gra we dwóch (mode=host|join, server=, nick=),
// oraz jednorazowo ustawia domyślne wartości Pegazika (polski, motyw, bez sprawdzania aktualizacji i osiągnięć).
void AfterConfigLoad(Config &cfg, const Path &internalDataDir);

}  // namespace Pegazik

// Zdefiniowane w Core/Config.cpp (potrzebuje tabeli sekcji g_sectionMeta): wczytuje wszystkie
// ustawienia obecne w podanym pliku INI, tak jakby były w ppsspp.ini.
void ConfigApplyIniSections(IniFile &ini);
