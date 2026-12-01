// Pegazik: ustawienia PPSSPP sterowane z aplikacji Pegazik. Opis w Core/PegazikConfig.h.

#include <cmath>
#include <cstdlib>
#include <string>

#include "Common/Data/Format/IniFile.h"
#include "Common/File/FileUtil.h"
#include "Common/File/Path.h"
#include "Common/Log.h"
#include "Core/Config.h"
#include "Core/PegazikConfig.h"

namespace Pegazik {

// Wersja jednorazowych ustawień domyślnych Pegazika (iPegazikDefaults). Podnieś, gdy dochodzi nowa.
static constexpr int kDefaultsVersion = 1;

static std::string ReadText(const Path &file) {
	std::string txt;
	if (File::Exists(file))
		File::ReadTextFileToString(file, &txt);
	return txt;
}

// Wywołuje fn(klucz, wartość) dla każdego wiersza "klucz=wartość".
template <typename F>
static void ForEachLine(const std::string &txt, F fn) {
	size_t pos = 0;
	while (pos < txt.size()) {
		size_t e = txt.find('\n', pos);
		if (e == std::string::npos) e = txt.size();
		std::string line = txt.substr(pos, e - pos);
		pos = e + 1;
		if (!line.empty() && line.back() == '\r') line.pop_back();
		const size_t eq = line.find('=');
		if (eq != std::string::npos) fn(line.substr(0, eq), line.substr(eq + 1));
	}
}

static void OneTimeDefaults(Config &cfg) {
	// Menu PPSSPP po polsku i kolory Pegazika (assets/themes/pegazik.ini) bez animowanego tła.
	if (cfg.iPegazikLang < 1) {
		cfg.sLanguageIni = "pl_PL";
		cfg.iPegazikLang = 1;
	}
	if (cfg.iPegazikTheme < 1) {
		cfg.sThemeName = "Pegazik";
		cfg.iBackgroundAnimation = 0;
		cfg.iPegazikTheme = 1;
	}
	// Pegazik sam dostarcza nowe wersje PPSSPP, a osiągnięcia wymagają konta RetroAchievements –
	// oba wyłączone. Wysyłanie raportów do twórców PPSSPP zostaje opcją w menu Pegazika (domyślnie wyłączone).
	if (cfg.iPegazikDefaults < 1) {
		cfg.bCheckForNewVersion = false;
		cfg.bAchievementsEnable = false;
		if (cfg.sReportHost != "") cfg.sReportHost = "default";  // "default" = wyłączone, dopóki użytkownik nie włączy
	}
	cfg.iPegazikDefaults = kDefaultsVersion;
}

static void ApplySettingsPackage(Config &cfg, const Path &dir) {
	// Stosujemy raz – gdy numer paczki jest nowszy niż ostatnio zastosowany – żeby późniejsze zmiany
	// w menu samego PPSSPP nie były nadpisywane przy każdym starcie.
	int seq = 0;
	IniFile ini;
	ForEachLine(ReadText(dir / "pegazik_ppsspp.txt"), [&](const std::string &k, const std::string &v) {
		if (k == "seq") { seq = atoi(v.c_str()); return; }
		const size_t dot = k.rfind('.');
		if (dot != std::string::npos) ini.GetOrCreateSection(k.substr(0, dot))->Set(k.substr(dot + 1), v);
	});
	if (seq > cfg.iPegazikCfgSeq) {
		INFO_LOG(Log::Config, "Pegazik: applying settings package %d", seq);
		ConfigApplyIniSections(ini);
		cfg.iPegazikCfgSeq = seq;
	}
}

static void ApplyNetplay(Config &cfg, const Path &dir) {
	// mode=host – ten telefon uruchamia wbudowany serwer, mode=join – łączy się z serwerem server=.
	// Pusty plik po grze we dwóch przywraca zwykłe ustawienia (sieć wyłączona, domyślny serwer).
	std::string mode, server, nick;
	ForEachLine(ReadText(dir / "pegazik_net.txt"), [&](const std::string &k, const std::string &v) {
		if (k == "mode") mode = v; else if (k == "server") server = v; else if (k == "nick") nick = v;
	});
	if (mode == "host" || (mode == "join" && !server.empty())) {
		INFO_LOG(Log::Config, "Pegazik: ad hoc %s, server '%s'", mode.c_str(), server.c_str());
		cfg.bEnableWlan = true;
		cfg.bEnableAdhocServer = mode == "host";
		cfg.bAdhocUseUdp = false;  // wbudowany serwer działa tylko przez TCP
		cfg.sProAdhocServer = mode == "host" ? "127.0.0.1" : server;
		if (!nick.empty()) cfg.sNickName = nick;
		cfg.iPegazikNet = 1;
	} else if (cfg.iPegazikNet == 1) {
		INFO_LOG(Log::Config, "Pegazik: ad hoc off, restoring network settings");
		cfg.bEnableWlan = false;
		cfg.bEnableAdhocServer = false;
		cfg.sProAdhocServer = DefaultProAdhocServer();
		cfg.iPegazikNet = 0;
	}
}

static void ApplyTouchScale(Config &cfg, const Path &dir) {
	// Przy zmianie wielkości – i jednorazowo przy starym ppsspp.ini – układ przycisków liczy się od nowa.
	float want = kTouchScale;
	const std::string txt = ReadText(dir / "pegazik_touch.txt");
	if (!txt.empty()) {
		const float v = (float)atof(txt.c_str());
		if (v >= 0.8f && v <= 3.0f) want = v;
	}
	if (cfg.iPegazikTouchLayout < 1 || fabsf(want - cfg.fPegazikTouchScale) > 0.01f) {
		INFO_LOG(Log::Config, "Pegazik: touch control scale %.2f -> %.2f, resetting layout", cfg.fPegazikTouchScale, want);
		cfg.fPegazikTouchScale = want;
		cfg.touchControlsLandscape.ResetLayout();
		cfg.touchControlsPortrait.ResetLayout();
		cfg.iPegazikTouchLayout = 1;
	}
}

void AfterConfigLoad(Config &cfg, const Path &dir) {
	OneTimeDefaults(cfg);
	ApplySettingsPackage(cfg, dir);
	ApplyNetplay(cfg, dir);
	ApplyTouchScale(cfg, dir);
}

}  // namespace Pegazik
