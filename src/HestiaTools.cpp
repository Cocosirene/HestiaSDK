#include <Arduino.h>
#include "HestiaTools.h"

// ======================================================================
//       INTERNAL DATA (isolated inside the namespace)
// ======================================================================
namespace HestiaTools {

  std::map<String, unsigned long> tempod;
  std::map<String, unsigned long> tmsmap;


  // ======================================================================
  //                     FUNCTION : Tempo()
  // ======================================================================
  bool Tempo(String name, unsigned long tms, String action) {
    unsigned long now = millis();

    // Auto-create data entries if missing
    if (tempod.find(name) == tempod.end()) {
      tempod[name] = 0;
      tmsmap[name] = tms;
    }

    // ---------------- ONE-SHOT : Init ----------------
    if (action == "oneshotInit") {
      tempod[name] = now + tms;
      tmsmap[name] = tms;
      return true;
    }

    // ---------------- ONE-SHOT : finished? ----------------
    if (action == "oneshot?") {
      if (tempod[name] == 0 || now <= tempod[name]) return false;
      return true;
    }

    // ---------------- ONE-SHOT : running? ----------------
    if (action == "oneshotON?") {
      if (tempod[name] == 0) {
        return false;
      }
      if (now <= tempod[name]) {
        return true;
      }
      return false;
    }

    // ---------------- ONE-SHOT : cancel ----------------
    if (action == "oneshotCancel") {
      tempod[name] = 0;
      tmsmap[name] = 0;
      return true;
    }

    // ---------------- REARMABLE TIMER ----------------
    if (action == "rearmable") {
      if (now >= tempod[name]) {
        tempod[name] = now + tms;
        tmsmap[name] = tms;
        return true;
      }
    }

    return false;
  }

  // ======================================================================
  //                    FUNCTION : TempoRead()
  // ======================================================================
  String TempoRead(String name, String action) {
    unsigned long now = millis();
    String buffer = "";
    long loc = 0;

    if (action == "Timer") {
      loc = tempod[name] - now;

      if (now > tempod[name]) return "0";

      if (loc < 60000)
        return String(loc / 1000) + " sec";
      else
        return String(loc / 60000) + " min";
    }

    if (action == "Elapsed") {
      loc = now + tmsmap[name] - tempod[name];

      if (loc <= 0) return "0";

      if (loc < 60000)
        return String(loc / 1000) + " sec";
      else
        return String(loc / 60000) + " min";
    }

    return "";
  }

  // ======================================================================
  //                     ISO-8601 TIMESTAMP
  // ======================================================================
  String timeStampISO() {
    unsigned long ms = millis() % 1000;

    time_t nowSec = time(nullptr);
    struct tm* t = gmtime(&nowSec);

    char buf[40];
    snprintf(buf, sizeof(buf),
             "%04d-%02d-%02dT%02d:%02d:%02d.%03luZ",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec,
             ms);

    return String(buf);
  }

  // ======================================================================
  //                     JSON LOG FOR CONSOLE
  // ======================================================================
  String logJSON(const String& msg) {
    String out = "{\"ts\":\"";
    out += timeStampISO();
    out += "\",\"msg\":\"";
    out += msg;
    out += "\"}";
    return out;
  }

} // namespace HestiaTools
