#include "BoardScreens.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "../../Pins.h"
#include "../../app/Board.h"
#include "../../app/Context.h"
#include "../../app/ErrorCodes.h"
#include "../../hw/PowerMonitor.h"
#include "../../ui/DialogScreen.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {

constexpr ErrorCode FAULT_CODES[] = {ErrorCode::InaStale,  ErrorCode::PowerMismatch, ErrorCode::Fuse,
                                     ErrorCode::Charger,   ErrorCode::ChargingFalls, ErrorCode::MainsNotSupplying,
                                     ErrorCode::NoBattery, ErrorCode::WrongAdapter,  ErrorCode::Charger};

const char* volts(char* buf, size_t n, float v) {
  char num[16];
  snprintf(buf, n, "%s V", fmtNumber(num, sizeof num, v, 2));
  return buf;
}

const char* okText(bool ok, uint16_t& color, const char* yes = "ok", const char* no = "keine Antwort") {
  color = ok ? RUN : ALARM_TEXT;
  return ok ? yes : no;
}

// h:mm:ss
const char* clock(char* buf, size_t n, uint32_t s) {
  snprintf(buf, n, "%lu:%02lu:%02lu", static_cast<unsigned long>(s / 3600), static_cast<unsigned long>(s / 60 % 60),
           static_cast<unsigned long>(s % 60));
  return buf;
}

const char* resetName(int32_t r) {
  switch (r) {
    case RP2040::PWRON_RESET: return "Ein";
    case RP2040::RUN_PIN_RESET: return "RUN (Watchdog)";
    case RP2040::SOFT_RESET: return "Software";
    case RP2040::WDT_RESET: return "int. Watchdog";
    case RP2040::DEBUG_RESET: return "Debug";
    case RP2040::GLITCH_RESET: return "Glitch";
    case RP2040::BROWNOUT_RESET: return "Spannung";
    default: return "?";
  }
}

const char* alarmTitle(int32_t id) {
  if (id <= 0 || id >= static_cast<int32_t>(AlarmId::Count)) return "?";
  return Alarms::text(static_cast<AlarmId>(id)).title;
}

// One line of the protocol (German, service only).
const char* eventText(char* buf, size_t n, const EventEntry& e) {
  char tmp[24];
  switch (static_cast<Event>(e.code)) {
    case Event::Boot: snprintf(buf, n, "Start: %s", resetName(e.arg)); break;
    case Event::AlarmRaised: snprintf(buf, n, "! %s", alarmTitle(e.arg)); break;
    case Event::AlarmAcknowledged: snprintf(buf, n, "OK: %s", alarmTitle(e.arg)); break;
    case Event::MainsLost: snprintf(buf, n, "Netzteil getrennt"); break;
    case Event::MainsBack: snprintf(buf, n, "Netzteil da"); break;
    case Event::PowerOff: {
      static const char* const WHY[] = {"?",      "Taste",       "Akku leer",     "Netzteil gezogen",
                                        "Update", "Ladeanzeige", "Nach Entnahme", "Laden fertig"};
      snprintf(buf, n, "Aus: %s", e.arg == 9 ? "Taste gehalten" : WHY[e.arg >= 1 && e.arg <= 7 ? e.arg : 0]);
      break;
    }
    case Event::Recovered: snprintf(buf, n, "Übernommen: %s", fmtVolume(tmp, sizeof tmp, e.arg / 100.0f)); break;
    case Event::RecoveryRefused: snprintf(buf, n, "Nicht übernommen (0x%02lx)", static_cast<unsigned long>(e.arg)); break;
    case Event::InfusionStart: snprintf(buf, n, "Infusion gestartet"); break;
    case Event::InfusionEnd: snprintf(buf, n, "Infusion beendet"); break;
    case Event::PowerFault: snprintf(buf, n, "Energie: %s", powerFaultCodes(tmp, sizeof tmp, static_cast<uint16_t>(e.arg))); break;
    case Event::I2cFault: snprintf(buf, n, "I²C: 0x%02lx", static_cast<unsigned long>(e.arg)); break;
    case Event::SafeMode: snprintf(buf, n, "Sicherer Modus"); break;
    default: snprintf(buf, n, "Ereignis %u", e.code); break;
  }
  return buf;
}

}  // namespace

const char* powerFaultCodes(char* buf, size_t n, uint16_t faults) {
  if (!faults) {
    snprintf(buf, n, "keine");
    return buf;
  }
  size_t used = 0;
  buf[0] = '\0';
  for (uint8_t i = 0; i < sizeof(FAULT_CODES) / sizeof(FAULT_CODES[0]); i++) {
    if (!(faults & (1u << i)) || used + 5 >= n) continue;
    used += static_cast<size_t>(snprintf(buf + used, n - used, used ? " E%u" : "E%u", errorNumber(FAULT_CODES[i])));
  }
  return buf;
}

// --- Energie --------------------------------------------------------------------------------------

void EnergyScreen::draw(Painter& p, const Rect& body) {
  const PowerManager& pm = ctx_.power;
  const Board& b = ctx_.board;
  char vin[16], vbat[16], ina[32], charge[16], cap[24], cycles[16], faults[40], num[16], num2[16];
  uint16_t inaColor = INFO;
  if (b.ina.online()) {
    snprintf(ina, sizeof ina, "%s V  %s A", fmtNumber(num, sizeof num, b.ina.busV(), 2),
             fmtSigned(num2, sizeof num2, b.ina.currentA(), 2, ""));
  } else {
    snprintf(ina, sizeof ina, "keine Antwort");
    inaColor = ALARM_TEXT;
  }
  if (pm.percent() >= 0) snprintf(charge, sizeof charge, "%d %%", pm.percent());
  else snprintf(charge, sizeof charge, "unbekannt");
  snprintf(cap, sizeof cap, "%s mAh", fmtNumber(num, sizeof num, pm.battery().capacityMah(), 0));
  fmtNumber(cycles, sizeof cycles, pm.battery().cycles(), 1);
  const char* stat = "?";
  uint16_t statColor = INFO;
  switch (b.charge.state()) {
    case ChargeStat::Charging: stat = "lädt"; break;
    case ChargeStat::NotCharging: stat = "lädt nicht"; break;
    case ChargeStat::Fault:  // a charger fault, or the BMS holds charging above 4.05 V per cell (Plan 3.2)
      stat = "blinkt (Fehler/BMS)";
      statColor = WARN;
      break;
    default: break;
  }
  powerFaultCodes(faults, sizeof faults, pm.faults());

  const InfoRow rows[] = {
      {"Netzteil", volts(vin, sizeof vin, b.analog.vinV()), pm.mains() ? INFO : TEXT_DIM},
      {"Akku (ADC)", volts(vbat, sizeof vbat, b.analog.vbatV()), INFO},
      {"INA226", ina, inaColor},
      {"Ladestand", charge, INFO},
      {"Kapazität", cap, INFO},
      {"Zyklen", cycles, INFO},
      {"Lader", stat, statColor},
      {"Fehler", faults, pm.faults() ? WARN : RUN},
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 8);
}

uint8_t EnergyScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}

void EnergyScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

// --- Geräte ---------------------------------------------------------------------------------------

const char* DevicesScreen::driverText(char* buf, size_t n, uint16_t& color) const {
  const uint8_t code = ctx_.pump.driveIssueCode();
  color = code ? ALARM_TEXT : ctx_.pump.driverWarm() ? WARN : RUN;
  switch (code) {
    case 0: snprintf(buf, n, ctx_.pump.driverWarm() ? "warm (E25)" : "ok"); break;
    case 24: snprintf(buf, n, "keine Antwort (E24)"); break;
    case 25: snprintf(buf, n, "überhitzt (E25)"); break;
    case 26: snprintf(buf, n, "Kurzschluss (E26)"); break;
    default: snprintf(buf, n, "Fehler (E%u)", code); break;
  }
  return buf;
}

void DevicesScreen::draw(Painter& p, const Rect& body) {
  const Board& b = ctx_.board;
  char xp[32], bus[40], wd[24], drv[32];
  uint16_t cXp, cIna, cFram, cDrv, cLc, cBus = INFO, cWd = INFO, cAlm = INFO;
  okText(b.expander.ok(), cXp);
  if (!b.expander.ok()) snprintf(xp, sizeof xp, "keine Antwort (E60)");
  else if (b.expander.reinits()) snprintf(xp, sizeof xp, "ok, %lu× neu", static_cast<unsigned long>(b.expander.reinits()));
  else snprintf(xp, sizeof xp, "ok");
  const I2cBus::Stats& st = b.i2c.stats();
  snprintf(bus, sizeof bus, "%lu NACK, %lu Zeit", static_cast<unsigned long>(st.nack),
           static_cast<unsigned long>(st.timeout));
  if (st.timeout) cBus = WARN;
  const bool wdOn = b.watchdog.enabled(b.expander);
  snprintf(wd, sizeof wd, wdOn ? "an" : "aus");
  if (!wdOn) cWd = TEXT_DIM;
  const char* alm = b.alarmLatch.fault() ? "Fehler" : b.alarmLatch.armed() ? "scharf" : "aus";
  if (b.alarmLatch.fault()) cAlm = ALARM_TEXT;
  else if (!b.alarmLatch.armed()) cAlm = TEXT_DIM;
  const char* lc = !ctx_.loadCell.online() ? "keine Antwort (E10)"
                   : ctx_.loadCell.calibrated() ? "ok"
                                                : "nicht kalibriert (E12)";
  cLc = !ctx_.loadCell.online() ? ALARM_TEXT : ctx_.loadCell.calibrated() ? RUN : WARN;

  const InfoRow rows[] = {
      {"Port-Erweiterung", xp, cXp},
      {"INA226", okText(b.ina.online(), cIna), cIna},
      {"FRAM", okText(b.fram.present(), cFram, "ok", "fehlt"), cFram},
      {"I²C", bus, cBus},
      {"Motortreiber", driverText(drv, sizeof drv, cDrv), cDrv},
      {"Kraftsensor", lc, cLc},
      {"Watchdog", wd, cWd},
      {"Stromausfall-Alarm", alm, cAlm},
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 8);
}

uint8_t DevicesScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}

void DevicesScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

// --- Zähler ---------------------------------------------------------------------------------------

void CountersScreen::draw(Painter& p, const Rect& body) {
  const Counters& c = ctx_.storage.counters();
  char starts[32], wdr[32], bo[16], off[16], inf[16], done[16], rec[16], ev[16];
  snprintf(starts, sizeof starts, "%lu (warm %lu)", static_cast<unsigned long>(c.boots),
           static_cast<unsigned long>(c.warmBoots));
  snprintf(wdr, sizeof wdr, "%lu (Folge %u)", static_cast<unsigned long>(c.watchdogResets), c.resetsInRow);
  snprintf(bo, sizeof bo, "%lu", static_cast<unsigned long>(c.brownouts));
  snprintf(off, sizeof off, "%lu", static_cast<unsigned long>(c.orderlyOffs));
  snprintf(inf, sizeof inf, "%lu", static_cast<unsigned long>(c.infusionsStarted));
  snprintf(done, sizeof done, "%lu", static_cast<unsigned long>(c.infusionsCompleted));
  snprintf(rec, sizeof rec, "%lu", static_cast<unsigned long>(c.recoveries));
  snprintf(ev, sizeof ev, "%u", ctx_.storage.eventCount());
  const bool fram = ctx_.storage.present();
  const InfoRow rows[] = {
      {"Starts", starts, INFO},
      {"Watchdog", wdr, c.watchdogResets ? WARN : INFO},
      {"Spannungseinbrüche", bo, c.brownouts ? WARN : INFO},
      {"Geordnet aus", off, INFO},
      {"Infusionen", inf, INFO},
      {"davon beendet", done, INFO},
      {"Übernommen", rec, INFO},
      {"Ereignisse", fram ? ev : "kein FRAM", fram ? INFO : WARN},
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 8);
}

bool CountersScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Ok) return false;
  if (e.action != KeyAction::Press || !ctx_.storage.present()) return true;
  Dialog d;
  d.icon = Icon::Reset;
  d.color = WARN;
  d.title = "Zähler zurücksetzen?";
  d.message = "Alle Zähler beginnen wieder bei 0. Protokoll und Diagnose-Log bleiben.";
  d.okLabel = "Ja";
  d.backLabel = "Nein";
  d.backPrimary = true;
  Context& c = ctx_;
  ctx_.dialog.open(ctx_.ui, d, [&c] {
    c.storage.resetCounters();
    c.ui.toast("Zähler zurückgesetzt.", RUN, TOAST_MS, Icon::Check);
  });
  return true;
}

uint8_t CountersScreen::softkeys(Softkey* out, uint8_t max) const {
  if (!ctx_.storage.present()) return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Zurücksetzen"}});
}

void CountersScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

// --- Diagnose-Log --------------------------------------------------------------------------------

void DiagLogScreen::draw(Painter& p, const Rect& body) {
  const diag::DiagLog& d = ctx_.diag;
  char size[24], used[32], nums[32], queue[16], lost[16];
  const bool on = d.enabled();
  snprintf(size, sizeof size, "%lu KB", static_cast<unsigned long>(d.capacity() * sizeof(diag::Record) / 1024));
  snprintf(used, sizeof used, "%lu von %lu", static_cast<unsigned long>(d.used()),
           static_cast<unsigned long>(d.capacity()));
  if (d.used()) {
    snprintf(nums, sizeof nums, "%lu bis %lu", static_cast<unsigned long>(d.firstSeq()),
             static_cast<unsigned long>(d.lastSeq()));
  } else {
    snprintf(nums, sizeof nums, "keine");
  }
  snprintf(queue, sizeof queue, "%u", d.queued());
  snprintf(lost, sizeof lost, "%lu", static_cast<unsigned long>(d.dropped()));
  const InfoRow rows[] = {
      {"Speicher", on ? size : "aus (Flash Size)", on ? INFO : WARN},
      {"Einträge", on ? used : "-", INFO},
      {"Nummern", on ? nums : "-", INFO},
      {"Warteschlange", queue, INFO},
      {"Verloren", lost, d.dropped() ? WARN : INFO},
      {"Zustand", !on ? "aus" : d.clearing() ? "wird gelöscht" : "zeichnet auf", d.clearing() ? WARN : RUN},
      {"Auslesen", "über USB", INFO},
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 7);
}

uint8_t DiagLogScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}

void DiagLogScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

// --- Protokoll ------------------------------------------------------------------------------------

void LogScreen::onEnter() {
  if (enteredFresh()) first_ = 0;
}

bool LogScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Up && e.key != Key::Down) return false;
  if (e.action == KeyAction::Press || e.action == KeyAction::Repeat) {
    const uint16_t n = ctx_.storage.eventCount();
    const uint16_t last = n > VISIBLE ? static_cast<uint16_t>(n - VISIBLE) : 0;
    if (e.key == Key::Down && first_ < last) first_++;
    if (e.key == Key::Up && first_ > 0) first_--;
    invalidate();
  }
  return true;
}

void LogScreen::draw(Painter& p, const Rect& body) {
  const Rect area(body.x + MARGIN, body.y + 4, body.w - 2 * MARGIN - 8, body.h - 8);
  const uint16_t n = ctx_.storage.eventCount();
  if (n == 0) {
    hint(p, area, ctx_.storage.present() ? "Noch keine Ereignisse." : "Kein FRAM: kein Protokoll.");
    return;
  }
  for (uint8_t i = 0; i < VISIBLE && first_ + i < n; i++) {
    EventEntry e;
    if (!ctx_.storage.event(static_cast<uint16_t>(first_ + i), e)) continue;
    const Rect r = area.row(i, VISIBLE);
    char text[48], when[24], t[16];
    // Time since the start of its run; the start number only for an earlier run.
    if (e.boot == ctx_.storage.bootNumber()) snprintf(when, sizeof when, "%s", clock(t, sizeof t, e.uptimeS));
    else snprintf(when, sizeof when, "S%u %s", e.boot, clock(t, sizeof t, e.uptimeS));
    const int16_t ww = p.textWidth(when, FONT_BODY);
    p.text(Rect(r.x, r.y, r.w - ww - 6, r.h), eventText(text, sizeof text, e), FONT_BODY, TEXT);
    p.text(r, when, FONT_BODY, TEXT_DIM, Align::Right);
    if (i + 1 < VISIBLE) p.hline(r.x, static_cast<int16_t>(r.bottom() - 1), r.w, mix(BG, LINE, 150));
  }
  widgets::scrollBar(p, Rect(body.right() - MARGIN - 3, area.y, 3, area.h), first_, VISIBLE, n);
}

uint8_t LogScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "Blättern", false, Key::Down}});
}

void LogScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
