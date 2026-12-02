#include "SystemInfoScreen.h"
#include <Arduino.h>
#include <string.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../ui/Format.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {

// __DATE__ ("Oct  4 2026") and __TIME__ ("14:22:05") as "04.10.2026 14:22".
const char* buildDate(char* buf, size_t n) {
  static const char* const MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const char* d = __DATE__;
  const char* t = __TIME__;
  int month = 0;
  for (int i = 0; i < 12; i++) {
    if (strncmp(d, MONTHS + 3 * i, 3) == 0) month = i + 1;
  }
  const int day = (d[4] == ' ' ? 0 : d[4] - '0') * 10 + (d[5] - '0');
  snprintf(buf, n, "%02d.%02d.%.4s %.5s", day, month, d + 7, t);
  return buf;
}

}  // namespace

void SystemInfoScreen::draw(Painter& p, const Rect& body) {
  char built[24], up[32], loop[24], cpu[16], heap[16], temp[24], num[16];
  const uint32_t s = millis() / 1000;
  snprintf(up, sizeof(up), "%lu h %02lu min %02lu s", static_cast<unsigned long>(s / 3600),
           static_cast<unsigned long>(s / 60 % 60), static_cast<unsigned long>(s % 60));
  snprintf(loop, sizeof(loop), "%s /s", fmtNumber(num, sizeof(num), ctx_.stats.loopHz, 0));
  snprintf(cpu, sizeof(cpu), "%lu MHz", static_cast<unsigned long>(rp2040.f_cpu() / 1000000));
  snprintf(heap, sizeof(heap), "%lu kB", static_cast<unsigned long>(rp2040.getFreeHeap() / 1024));
  snprintf(temp, sizeof(temp), "%s °C", fmtNumber(num, sizeof(num), analogReadTemp(), 1));
  const SettingsSource src = ctx_.settings.source();
  const InfoRow rows[] = {
      {"Firmware", cfg::FW_VERSION, INFO},
      {"Erstellt", buildDate(built, sizeof(built)), INFO},
      {"Laufzeit", up, INFO},
      {"Hauptschleife", loop, ctx_.stats.loopHz >= 200.0f ? INFO : WARN},
      {"Prozessortakt", cpu, INFO},
      {"Freier Speicher", heap, INFO},
      {"Chiptemperatur", temp, INFO},
      {"Einstellungen", Settings::sourceName(src), INFO},  // defaults (first start) are no warning
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 8);
}

uint8_t SystemInfoScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}

void SystemInfoScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
