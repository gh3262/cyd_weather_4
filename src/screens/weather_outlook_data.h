#ifndef WEATHER_OUTLOOK_DATA_H
#define WEATHER_OUTLOOK_DATA_H

#include <ArduinoJson.h>

static const char *const WEATHER_OUTLOOK_FEED = "pages4.om-weatherdesc";

bool weatherOutlookColor(const char *name, uint16_t &color);
const char *validateWeatherOutlook(JsonDocument &document);

#endif
