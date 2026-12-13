// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Live monitoring voor de webapp: datastroom naar de server, netwerk, tunnel en de Pi zelf.
// Alleen actief als de webapp aan staat (GIIJ_WEB_PORT). Alle functies in de GUI-thread aanroepen.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#ifndef PREEK_MONITOR_H
#define PREEK_MONITOR_H

#include "third_party/nlohmann/json.hpp"
#include <string>

namespace preek {

void monitor_start();
void monitor_note_connected();
void monitor_note_disconnected();
std::string monitor_json();               // volledige meting met geschiedenis
void monitor_summary(nlohmann::json &j);  // korte samenvatting voor /api/state

} // namespace preek

#endif
