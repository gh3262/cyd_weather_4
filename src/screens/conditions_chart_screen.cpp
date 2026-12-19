#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/screen_repaint.h"
#include "screens/weather_outlook_data.h"
#include <ArduinoJson.h>
#include <cstring>
#include <utility>
#include <vector>

static const char *const CONDITIONS_FEED = "pages4.dailyweatherdesc";
static const uint32_t STALE_AFTER_MS = 2U * 60U * 60U * 1000U;
static const int CHART_X = 72;
static const int HOUR_WIDTH = (SCREEN_WIDTH - CHART_X - 8) / 24;
static const int CHART_TOP = HEADER_HEIGHT + 30;
static const int BAR_HEIGHT = 38;
static const int DAY_SPACING = BAR_HEIGHT + 4;
static const int LEGEND_TOP = HEADER_HEIGHT + (NAV_Y - HEADER_HEIGHT) * 2 / 3;
static const int LEGEND_LINE_HEIGHT = 12;
static const int LEGEND_ROWS = (NAV_Y - LEGEND_TOP) / LEGEND_LINE_HEIGHT;
static const int LEGEND_LEFT = 10;
static const int LEGEND_RIGHT = SCREEN_WIDTH / 2 + 10;
static const size_t LEGEND_LINES_PER_COLUMN = LEGEND_ROWS;
static const size_t LEGEND_PAGE_LINES = LEGEND_LINES_PER_COLUMN * 2;
static const size_t LEGEND_LINE_CHARS = (SCREEN_WIDTH / 2 - 2 * LEGEND_LEFT) / 6;

struct ConditionsDay
{
    unsigned date;
    char label[6];
    uint16_t hours[24];
};

struct ConditionsLegendEntry
{
    String description;
    uint16_t color;
};

struct ConditionsForecast
{
    ConditionsDay days[3] = {};
    std::vector<ConditionsLegendEntry> legend;
};

static ConditionsForecast forecast;
static bool feedActive = false;
static bool parsed = false;
static bool hasForecast = false;
static bool failed = false;
static bool rendered = false;
static bool renderedStale = false;
static uint32_t lastRevision = 0;
static uint32_t lastAttemptAt = 0;
static size_t legendFirstLine = 0;
static size_t legendLineCount = 0;

static bool parseDate(const char *text, unsigned &date, int &hour, char (&label)[6])
{
    if (!text || strlen(text) != 11 || text[8] != '-')
        return false;
    for (int i = 0; i < 11; ++i)
        if (i != 8 && (text[i] < '0' || text[i] > '9'))
            return false;

    const unsigned year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 +
                          (text[2] - '0') * 10 + text[3] - '0';
    const unsigned month = (text[4] - '0') * 10 + text[5] - '0';
    const unsigned day = (text[6] - '0') * 10 + text[7] - '0';
    hour = (text[9] - '0') * 10 + text[10] - '0';
    static const unsigned daysPerMonth[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (!year || month < 1 || month > 12 || hour > 23)
        return false;
    unsigned maxDay = daysPerMonth[month - 1];
    if (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
        ++maxDay;
    if (!day || day > maxDay)
        return false;
    date = year * 10000 + month * 100 + day;
    label[0] = text[4]; label[1] = text[5]; label[2] = '-';
    label[3] = text[6]; label[4] = text[7]; label[5] = '\0';
    return true;
}

static const char *parseConditionsForecast(const char *payload, ConditionsForecast &result)
{
    JsonDocument filter;
    filter[0]["date"] = true;
    filter[0]["weather_color"] = true;
    filter[0]["summary"][0]["weather_description"] = true;
    filter[0]["summary"][0]["weather_color"] = true;
    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, payload, DeserializationOption::Filter(filter));
    if (error)
        return error.c_str();
    if (!document.is<JsonArrayConst>())
        return "expected an array";

    ConditionsForecast next;
    uint32_t seen[3] = {};
    size_t dayCount = 0;
    size_t hourCount = 0;
    bool hasSummary = false;
    for (JsonVariantConst entry : document.as<JsonArrayConst>())
    {
        if (!entry.is<JsonObjectConst>())
            return "expected objects";
        if (entry["summary"].is<JsonArrayConst>())
        {
            if (hasSummary)
                return "duplicate summary";
            hasSummary = true;
            for (JsonVariantConst item : entry["summary"].as<JsonArrayConst>())
            {
                const char *description = item["weather_description"].as<const char *>();
                const char *colorName = item["weather_color"].as<const char *>();
                uint16_t color;
                if (!description || !*description || !colorName ||
                    !weatherOutlookColor(colorName, color))
                    return "invalid summary entry";
                ConditionsLegendEntry legendEntry;
                legendEntry.description = description;
                if (legendEntry.description.length() != strlen(description))
                    return "could not allocate summary text";
                legendEntry.color = color;
                next.legend.push_back(std::move(legendEntry));
            }
            continue;
        }

        unsigned date;
        int hour;
        char label[6];
        const char *colorName = entry["weather_color"].as<const char *>();
        uint16_t color;
        if (!parseDate(entry["date"].as<const char *>(), date, hour, label) ||
            !colorName || !weatherOutlookColor(colorName, color))
            return "invalid hourly entry";
        size_t day = 0;
        while (day < dayCount && next.days[day].date != date)
            ++day;
        if (day == dayCount)
        {
            if (dayCount == 3)
                return "expected three days";
            next.days[day].date = date;
            memcpy(next.days[day].label, label, sizeof(label));
            ++dayCount;
        }
        const uint32_t bit = 1UL << hour;
        if (seen[day] & bit)
            return "duplicate hour";
        seen[day] |= bit;
        next.days[day].hours[hour] = color;
        ++hourCount;
    }
    if (hourCount != 72 || dayCount != 3 || seen[0] != 0xffffff ||
        seen[1] != 0xffffff || seen[2] != 0xffffff || !hasSummary || next.legend.empty())
        return "expected 72 hours and a nonempty summary";
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = i + 1; j < 3; ++j)
            if (next.days[j].date < next.days[i].date)
                std::swap(next.days[i], next.days[j]);
    result = std::move(next);
    return nullptr;
}

static size_t drawLegend()
{
    size_t lineNumber = 0;
    for (const ConditionsLegendEntry &entry : forecast.legend)
    {
        const char *text = entry.description.c_str();
        while (*text)
        {
            char line[LEGEND_LINE_CHARS + 1];
            size_t length = 0;
            while (*text && length < LEGEND_LINE_CHARS)
            {
                const unsigned char c = static_cast<unsigned char>(*text++);
                if (c >= 0x20 && c < 0x7f)
                    line[length++] = static_cast<char>(c);
            }
            if (!length)
                continue;
            line[length] = '\0';
            if (lineNumber >= legendFirstLine &&
                lineNumber - legendFirstLine < LEGEND_PAGE_LINES)
            {
                const size_t pageLine = lineNumber - legendFirstLine;
                const bool rightColumn = pageLine >= LEGEND_LINES_PER_COLUMN;
                const size_t row = pageLine % LEGEND_LINES_PER_COLUMN;
                gfx->setTextColor(entry.color);
                gfx->setCursor(rightColumn ? LEGEND_RIGHT : LEGEND_LEFT,
                               LEGEND_TOP + static_cast<int>(row) * LEGEND_LINE_HEIGHT);
                gfx->print(line);
            }
            ++lineNumber;
        }
    }
    return lineNumber;
}

static void drawConditions(bool stale)
{
    gfx->fillRect(0, HEADER_HEIGHT, SCREEN_WIDTH, NAV_Y - HEADER_HEIGHT,
                  COLOR_BACKGROUND);
    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextWrap(false);
    gfx->setTextColor(stale ? COLOR_WARNING : COLOR_TEXT);
    gfx->setCursor(4, 33);
    gfx->print(!hasForecast ? (failed ? "Forecast unavailable" :
                              stale ? "Offline" : "Loading forecast...")
                           : stale ? "Stale" : "Hourly conditions");
    legendLineCount = 0;
    if (hasForecast)
    {
        const char *const labels[] = {"00", "03", "06", "09", "12", "15", "18", "21", "24"};
        gfx->setTextColor(CYD_CYAN);
        for (int i = 0; i < 9; ++i)
        {
            gfx->setCursor(CHART_X + HOUR_WIDTH * (i == 8 ? 24 : i * 3), 45);
            gfx->print(labels[i]);
        }
        for (int day = 0; day < 3; ++day)
        {
            const int top = CHART_TOP + day * DAY_SPACING;
            gfx->setTextColor(COLOR_TEXT);
            gfx->setCursor(4, top + BAR_HEIGHT - 8);
            gfx->print(forecast.days[day].label);
            for (int hour = 0; hour < 24; ++hour)
            {
                gfx->fillRect(CHART_X + hour * HOUR_WIDTH, top, HOUR_WIDTH,
                              BAR_HEIGHT, forecast.days[day].hours[hour]);
                gfx->fillRect(CHART_X + hour * HOUR_WIDTH, top, 1, BAR_HEIGHT, CYD_BLACK);
            }
            gfx->fillRect(CHART_X + 24 * HOUR_WIDTH, top, 1, BAR_HEIGHT, CYD_BLACK);
        }
        legendLineCount = drawLegend();
    }
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextSize(2);
    if (legendLineCount > LEGEND_PAGE_LINES)
        drawNav2(legendFirstLine + LEGEND_PAGE_LINES >= legendLineCount ? "Up" : "More");
    else
        gfx->fillRect(NAV_X2, NAV_Y, NAV_WIDTH, NAV_HEIGHT, COLOR_BACKGROUND);
}

void refreshConditionsChartResults()
{
    uint32_t revision = 0, updatedAt = 0;
    const bool available = feedActive &&
        adafruitIOManager.getFeedValueRevision(CONDITIONS_FEED, revision) &&
        adafruitIOManager.getFeedUpdatedAt(CONDITIONS_FEED, updatedAt);
    bool changed = false;
    if (available && (!parsed || revision != lastRevision ||
                      (failed && updatedAt != lastAttemptAt)))
    {
        String payload;
        const char *error = adafruitIOManager.getFeedValue(CONDITIONS_FEED, payload)
            ? parseConditionsForecast(payload.c_str(), forecast)
            : "could not copy snapshot from feed cache";
        failed = error != nullptr;
        if (error)
            Serial.printf("Hourly Conditions: invalid %s: %s.\n", CONDITIONS_FEED, error);
        else
        {
            hasForecast = true;
            legendFirstLine = 0;
        }
        parsed = true;
        lastRevision = revision;
        lastAttemptAt = updatedAt;
        changed = true;
    }
    const bool stale = failed || WiFi.status() != WL_CONNECTED ||
        (hasForecast && (!available || millis() - updatedAt > STALE_AFTER_MS));
    if (!rendered || changed || stale != renderedStale)
    {
        drawConditions(stale);
        rendered = true;
        renderedStale = stale;
    }
}

void drawConditionsChartScreen()
{
    if (!ScreenRepaintScope::active())
    {
        parsed = false;
        hasForecast = false;
        legendFirstLine = 0;
        adafruitIOManager.cancelNumericHistory();
        feedActive = adafruitIOManager.setActiveFeeds(&CONDITIONS_FEED, 1);
        failed = !feedActive;
        if (!feedActive)
            Serial.printf("Hourly Conditions: could not activate %s.\n", CONDITIONS_FEED);
    }
    rendered = false;
    clearScreen(COLOR_BACKGROUND);
    titleBar("Hourly Conditions");
    drawNav1("Back");
    drawNav5("Home");
    refreshConditionsChartResults();
}

void enterConditionsChartScreen()
{
    state.currentScreen = SCREEN_CONDITIONS_CHART;
    drawCurrentScreen();
}

void handleConditionsChartTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterEightHourOutlookScreen();
    else if (legendLineCount > LEGEND_PAGE_LINES && navPressed2(x, y))
    {
        if (legendFirstLine + LEGEND_PAGE_LINES >= legendLineCount)
            legendFirstLine = 0;
        else
            legendFirstLine += LEGEND_PAGE_LINES;
        drawConditions(renderedStale);
    }
}
