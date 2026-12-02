#include "DriverScreen.h"
#include <Arduino.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {
// DRV_STATUS bits of the TMC2209
constexpr uint32_t OTPW = 1u << 0, OT = 1u << 1, S2GA = 1u << 2, S2GB = 1u << 3, S2VSA = 1u << 4,
                   S2VSB = 1u << 5, OLA = 1u << 6, OLB = 1u << 7, STST = 1u << 31;
constexpr uint32_t CS_ACTUAL_SHIFT = 16, CS_ACTUAL_MASK = 0x1F;
constexpr uint8_t TMC2209_VERSION = 0x21;
constexpr uint32_t POLL_MS = 500;
}  // namespace

void DriverScreen::onEnter() { poll(); }

void DriverScreen::poll() {
  lastPoll_ = millis();
  Motor& m = ctx_.motor;
  version_ = m.driverConnected() ? m.driverVersion() : 0;
  status_ = m.driverConnected() ? m.driverStatus() : 0;
  sg_ = m.driverConnected() ? m.stallGuard() : 0;
  invalidate();
}

void DriverScreen::update() {
  if (millis() - lastPoll_ >= POLL_MS) poll();
}

bool DriverScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Ok) return false;
  if (e.action != KeyAction::Press) return true;
  Motor& m = ctx_.motor;
  if (m.moving()) {
    ctx_.ui.toast("Erst wenn der Motor steht.", WARN);
    return true;
  }
  const bool ok = m.reinitDriver();
  ctx_.ui.toast(ok ? "Treiber antwortet." : "Keine Antwort vom Treiber.", ok ? RUN : ALARM, TOAST_MS,
                ok ? Icon::Check : Icon::Warning);
  poll();
  return true;
}

void DriverScreen::draw(Painter& p, const Rect& body) {
  const Motor& m = ctx_.motor;
  const bool online = m.driverConnected();
  const bool versionOk = online && version_ == TMC2209_VERSION;
  char conn[32], cur[24], micro[16], sg[40], mode[32], num[12];

  if (versionOk) snprintf(conn, sizeof(conn), "OK (0x%02X)", version_);
  else if (online) snprintf(conn, sizeof(conn), "Version 0x%02X?", version_);
  else snprintf(conn, sizeof(conn), "keine Antwort");
  snprintf(cur, sizeof(cur), "%u mA", static_cast<unsigned>(m.current()));
  snprintf(micro, sizeof(micro), "1/%u", static_cast<unsigned>(cfg::MICROSTEPS));
  if (m.stealthChop()) snprintf(mode, sizeof(mode), "leise bis %s mm/s", fmtNumber(num, sizeof(num), m.stealthMaxMmS(), 1));
  else snprintf(mode, sizeof(mode), "SpreadCycle");

  const char* temp = "--";
  const char* coils = "--";
  uint16_t tempC = TEXT_FAINT, coilC = TEXT_FAINT;
  if (online) {
    temp = (status_ & OT) ? "zu heiß" : (status_ & OTPW) ? "Vorwarnung" : "normal";
    tempC = (status_ & OT) ? ALARM_TEXT : (status_ & OTPW) ? WARN : RUN;
    const bool shorted = (status_ & (S2GA | S2GB | S2VSA | S2VSB)) != 0;
    const bool open = (status_ & (OLA | OLB)) != 0;
    coils = shorted ? "Kurzschluss" : open ? "offen" : "in Ordnung";
    coilC = shorted ? ALARM_TEXT : open ? WARN : RUN;
    snprintf(sg, sizeof(sg), "SG %u · CS %lu · %s", static_cast<unsigned>(sg_),
             static_cast<unsigned long>((status_ >> CS_ACTUAL_SHIFT) & CS_ACTUAL_MASK),
             (status_ & STST) ? "steht" : "läuft");
  } else {
    snprintf(sg, sizeof(sg), "--");
  }
  const bool ready = ctx_.pump.driverReady();
  const InfoRow rows[] = {
      {"Verbindung", conn, versionOk ? RUN : ALARM_TEXT},
      {"Bereit zum Fördern", ready ? "ja" : "nein", ready ? RUN : WARN},
      {"Motorstrom", cur, INFO},
      {"Modus", mode, INFO},
      {"Mikroschritte", micro, INFO},
      {"Temperatur", temp, tempC},
      {"Spulen", coils, coilC},
      {"Status", sg, online ? INFO : TEXT_FAINT},
  };
  infoTable(p, Rect(body.x + MARGIN, body.y + 5, body.w - 2 * MARGIN, body.h - 10), rows, 8);
}

uint8_t DriverScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Verbinden"}});
}

void DriverScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
