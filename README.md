# CYD Weather Display based on CYD-Framework Project

The goal of this project is to collect various weather feeds from AdafruitIO and
display different useful weather data such as current weather, forecasts, etc.

A PlatformIO weather display for the 4.0-inch AITRIP ESP32-32E CYD
(320x480 ST7796S display, shown in 480x320 landscape, with XPT2046 resistive
touch). It provides display, touch, navigation, sound, WiFi connection, and
clock building blocks alongside weather screens.

## Included framework features

- **Display and navigation:** shared CYD initialization, theme, title bar,
  navigation buttons, touch mapping, and button hit-testing.
  The bottom row has five equal slots: existing actions occupy positions
  1, 2, 4, and 5. Position 3 provides direct Forecast, Hourly, and Daily
  links on the Barometer, Temperatures, and Wind detail pages respectively;
  System uses it for WiFi, Tools for Battery, and WiFi Status for Scan.
  Serial touch logs include the bottom slot number (1-5), or `none` for
  touches outside the bar. Slot numbers indicate geometry,
  not whether the current screen has an active button there.
  With `CYD_TOUCH_DIAGNOSTICS=1` in `platformio.ini`, normal presses also log
  their initial and held coordinates at approximately 100 and 250 ms.
  Hold the same spot for one second, release, and repeat to check settling.
  Normal actions wait 100 ms and use the current coordinates, once per
  press. Presses released before then are ignored. `Touch accepted` logs
  show the coordinates used for the action; `Touch` logs show the initial
  reading. Set the flag to `0` to
  disable these extra logs; calibration and wake presses are excluded. WiFi
  setup touch coordinates are never logged, including in diagnostic mode.
- **Backlight timeout:** GPIO 27 starts HIGH (backlight on). After five
  minutes without a touch, it goes LOW to turn the backlight off, and the
  NeoPixel turns off. The onboard RGB LED is always off.
  Touch anywhere to wake it and restart the timer; the wake press does not
  activate buttons or beep, and must be released before another action.
  The NeoPixel resumes its current status on wake, including any status
  changes that occurred while the backlight was off.
  The timer starts after startup finishes, and a held touch keeps the light on.
  The processor, WiFi, feed polling, and screen updates continue normally;
  this is not processor sleep or display-controller power-down.
- **Battery diagnostics:** GPIO 34 is read and logged once at startup.
  The serial monitor (115200 baud) shows the calibrated ADC pin voltage and
  an estimated battery voltage using a 100 kΩ / 100 kΩ divider (2:1).
  Sampling continues once per minute regardless of the current screen or
  backlight state. Tools > Battery shows the current voltage, estimated charge,
  and a rolling 24-hour graph. History is kept in RAM and cleared on restart; missed sampling
  intervals appear as gaps.
  A circle at the right of the header checks voltage every five seconds:
  green above 3.85 V, yellow from 3.65 V through 3.85 V, red from 3.40 V
  to below 3.65 V, and flashing red below 3.40 V (500 ms on, 500 ms off). Flashing indicates a
  shutdown warning; the firmware does not automatically shut down. The
  warning is also logged when the voltage first enters the critical range.
  Verify the estimate against a multimeter; ADC and resistor tolerances affect
  accuracy, and the reading alone does not establish that a battery is present.
  The percentage is a rough voltage-based LiPo estimate, not a fuel gauge; load,
  charging, temperature, and battery condition affect it. It linearly interpolates
  between 3.30 V (0%), 3.50 V (8%), 3.70 V (23%), 3.80 V (40%), 3.90 V (60%),
  4.00 V (80%), and 4.20 V (100%), rounds to the nearest percent, and clamps
  outside that range.
- **WiFi connection:** asynchronously scans at startup and on retry. It prefers
  the last successfully saved touchscreen network, then the strongest known
  network from `credentials.h`. WiFi Status offers a network scanner and
  touchscreen password entry.
- **Status LED:** the onboard RGB LED stays off. A WS2812-compatible RGB
  NeoPixel on GPIO 32 shows WiFi status during startup, then battery status
  after WiFi has been continuously connected for five seconds. Battery colors
  use the header's voltage thresholds; critical battery flashes red slowly
  (one second on, one second off). If WiFi is disconnected for 30 seconds,
  two brief red flashes interrupt the battery indication every five seconds
  until it reconnects. An active weather alert takes priority and flashes red
  quickly at full brightness (150 ms on, 150 ms off). Other indications use
  10% brightness. Display sleep overrides all indications and turns it off.
  Connect GPIO 32 to the pixel's data input, share ground with the ESP32, and
  power the pixel from a suitable supply (not the GPIO pin). For a 5 V pixel,
  use a 3.3 V-to-5 V data level shifter and a series data resistor.
- **DS18B20 temperature:** a single externally powered sensor on GPIO 25 is
  read at startup and every 60 seconds. Fahrenheit readings and read failures
  appear on the 115200-baud serial console. Home shows the sensor reading in
  orange next to the yellow outdoor temperature, or `-- F` when unavailable.
  Tap the orange reading for a live chart of up to 24 hours of local readings.
  Failed readings leave gaps; history uses a fixed-size RAM buffer and is
  cleared on restart. Tools > Cali Temp sets a persistent Fahrenheit offset;
  saving also applies it to the retained history.
  Connect VDD and the data pull-up
  to 3.3 V and share ground with the ESP32.
- **Clock:** NTP synchronization at startup and on demand, local time zone
  configuration, title-bar clock, and time/date formatting helpers.
- **Touch calibration:** a four-target calibration screen accessible from
  Tools. Hold a stylus steadily on each target for about one second, then
  release. Short, unstable, or inconsistent readings are rejected;
  successful raw touch limits are saved in ESP32 non-volatile storage.
- **Sound:** non-blocking built-in tones and tone sequences for the speaker
  amplifier. Every active button plays a short 30 ms, 2.5 kHz beep when a
  press is detected: hit-test buttons with `buttonPressed()` (the `navPressed*`
  helpers already do) instead of `touchInRect()`, after checking that the
  button is active, so hidden or placeholder buttons stay silent. The beep
  blocks briefly so a following screen redraw cannot lengthen it.
- **Example screens:** Home, WiFi Status, System, and Tools demonstrate
  how to compose screens with the shared navigation layout.

The Home, Details, shared text-table, Barometer, Precipitation, Wind, Humidity,
AQI, Weather Outlook, Degree Days Summary, System, WiFi Status, Tools, Battery, Summary, Historic Temps,
Forecast, Wind Direction, and shared history chart
screens' rounded panels use `COLOR_PANEL_FILL` and
`COLOR_PANEL_OUTLINE` in `include/cyd_theme.h`. Change these theme colors to
update the panels and use them for matching panels on other screens.

If startup cannot connect, WiFi Status opens automatically (unless the user
has already navigated elsewhere). Tap **Scan** to see nearby 2.4 GHz networks,
use **Prev**/**Next** for additional results, and tap a network. Open networks
connect immediately; supported personal WPA/WPA2/WPA3 networks open a keyboard.
Networks with a saved or hardcoded password appear dark red, and their password
is prefilled and masked so it can be used or edited. If both sources contain
the same SSID, the last successfully saved password takes precedence.
The keyboard offers uppercase/lowercase, numbers, printable ASCII symbols,
space, delete, clear, and optional password reveal. WPA passwords require 8–63
printable ASCII characters or a 64-digit hexadecimal key. Hidden SSIDs,
enterprise authentication, WEP, and captive-portal sign-in are not supported.

Connection and scanning run without blocking the touch UI. A scan that has
not completed after 20 seconds is stopped and reported as failed; it can be
retried. A failed connection can also be retried; Back or Home cancels setup.
The most recently successful
touchscreen network is saved in ESP32 nonvolatile storage and preferred on
subsequent boots; a failed connection does not replace it. A storage error is
shown even if the current connection succeeds. **Saved WiFi credentials are
not encrypted unless ESP32 flash/NVS encryption is enabled.** Anyone with
physical access to an unencrypted device may be able to recover them.

## Project layout

```text
include/
  app.h                 Application state and screen interfaces
  cyd.h                 CYD helper umbrella header
  cyd_pins.h            Board pin and touch calibration definitions
  cyd_theme.h           Colors, fonts, dimensions, and navigation layout
  cyd_display.h         Display, title bar, clock, and button helpers
  cyd_touch.h           Touch initialization and navigation hit tests
  cyd_time.h            NTP synchronization and time/date helpers
  cyd_helpers.h         Backlight, battery ADC, and uptime helpers
  cyd_led.h             NeoPixel status LED helpers
  credentials*.h        WiFi/NTP settings template and local configuration
src/
  main.cpp              Startup, WiFi connect/maintain, screen table, touch loop
  cyd_globals.cpp       Shared display and touch objects
  cyd_led.cpp           NeoPixel WiFi, battery and alert status output
  temperature_sensor.*  Non-blocking DS18B20 conversion and serial logging
  adafruitio/
    adafruitio_manager.* Background worker: feed polling, value cache, history
    feed_catalog.csv     Editable feed catalog
    feed_catalog.cpp     Compiled feed definitions
    numeric_history.*    Timestamp parsing, bucketing, and aggregation
    numeric_history_page.h  Shared JSON page parser (firmware and tests)
    random_facts.*       Editable fact-feed list and random latest-text selection
  audio/
    sound_manager.*     Non-blocking sound playback
  battery/
    battery_history.h   Rolling one-minute battery voltage samples
  screens/
    Shared page building blocks:
    text_table_page.*   Reusable two-column, eight-row weather page layout
    text_block_page.*   Reusable word-wrapped long-text page layout
    history_chart_page.*  Reusable timestamped line/daily-bar history page
    screen_help.*       Shared text-only Help overlay
    screen_help_text.cpp  Editable Help drafts and page lookup
    screen_repaint.h    Preserve page state when closing Help
    Pure logic (no display code, native-tested):
    weather_descriptor.h  Pressure-based one-word forecast (Home)
    wind_direction_stats.*  Speed-weighted mean, range, steadiness, wind rose
    wind_direction_snapshot.h  Precomputed wind graphic JSON contract
    Weather screens:
    home_screen.cpp     Clock, temperature, weather word, random fact, navigation
    snapshot_screen.cpp, summary_screen.cpp, forecast_screen.cpp
    historic_temps_screen.cpp  Historic vs. today temperature text page
    details_screen.cpp  Hub for the detail pages below
    degree_days_screen.cpp, degree_days_history.h  HDD/CDD/historic degree-day chart
    humidity_screen.cpp Humidity, dewpoint, and temperature table
    humidity_hourly_screen.cpp  One-day humidity forecast band and line
    hourly_forecast.h  Shared single-day hourly temperature/humidity parser
    temperatures_screen.cpp, temperature_history_screen.cpp, temperature_daily_screen.cpp
    barometer_screen.cpp, barometer_history_screen.cpp
    precipitation_screen.cpp, precipitation_history_screen.cpp
    wind_screen.cpp     Wind table; Dir and Speed buttons
    wind_direction_screen.cpp  12-hour compass dial and wind rose
    wind_history_screen.cpp    72-hour speed/gust chart
    clouds_screen.cpp, clouds_history.h  Daily cloud ranges and sunshine forecast
    cloud_levels_screen.cpp, cloud_levels_history.h  Rolling hourly cloud levels
    snapshot_history_page.*   Shared combined-feed history loading/refresh
    astronomical_screen.cpp, alerts_screen.cpp (list, details, full text)
    System screens:
    system_screen.cpp, wifi_status_screen.cpp, wifi_setup_screen.cpp, tools_screen.cpp,
    touch_calibration_screen.cpp, battery_screen.cpp
  widgets/
    thermometer_widget.* Resizable thermometer graphic
    wind_widget.*        Small current-wind dial for Home
    line_chart_widget.*  Line, bar, range, precipitation, and overlay charts with Y scale
test/
  README                Native test build/run commands
  line_chart_widget/    Chart drawing against recording graphics stubs
  numeric_history/      History parsing/aggregation and manager with fake HTTP
  weather_descriptor/   Compile-time static_assert checks
  wind_direction_stats/ Wind direction statistics
  wind_direction_snapshot/ Wind graphic feed/parser/renderer integration
```

`main.cpp` routes each `Screen` enum value through a screen table. To add a
screen, define its draw, enter, and touch-handler functions, add its interface
to `include/app.h`, then add a matching entry to the table. Screens with live
data supply a `poll` function. Every 250 ms the router checks a thread-safe
feed-cache revision; it calls the visible screen's poll only after cached data
or history availability changes, or after a page/background-job redraw.
Unchanged fetches and failed requests do not trigger repeated formatting.
Home also checks its fact-rotation timer every 250 ms independently of cache changes.
Screens still compare displayed values before drawing; `refreshResults` is reserved for one-off
redraws when a background ping or NTP job finishes. Shared device
features are exposed through the CYD and sound helper headers.

Weather pages that use the common two-column layout can render up to eleven
rows with `drawTextTablePage()` and route their button touches through
`handleTextTablePageTouch()` from `src/screens/text_table_page.h`. Each row
uses the System screen's 9-point sans-serif font and chooses separate white,
yellow, cyan, or pink label/value colors. The page supplies its background
color, the base value-column x position (the renderer shifts columns 10 pixels
right and the label column ends 20 pixels before the value column), Back callback,
and optional navigation buttons in positions 2 and 4; Home is
provided in position 5 by the template. Position 3 is reserved and left empty.
The title bar keeps the shared system header color.
`drawTextTablePage()` resets the renderer's cache on entry.
`refreshTextTablePageRows()` leaves unchanged rows alone and clears only a
changed value's row area in the value column, preserving its label. Label or
label-color changes redraw that entire row. Layout/background changes clear
and redraw the content area, including spacer rows. Optional per-row offsets
can shift value text without moving the other rows.

The Barometer, Precipitation, Wind, and Humidity tables use the same panel
colors, with tighter row spacing so all forecast rows fit. Long cell values
are shortened with an ellipsis to keep them inside their columns.

Long-text feeds such as `om-current` use `drawTextBlockPage()` and
`handleTextBlockPageTouch()` from `src/screens/text_block_page.h`. The text is
word-wrapped in the same 9-point font into up to 12 visible lines, honors
newlines, hard-breaks words too wide for a line, and replaces the unsupported
degree symbol with a space. `firstLine` sets the first wrapped line to show,
and the optional `lineCount` output reports the total, so a page can use its
second and third buttons for Up/Down scrolling, or set `textTapAction` to
page when the text is tapped. A small arrow at the bottom right marks text
continuing below the visible lines. Call
`refreshTextBlockPageText()` to redraw only the text area when a feed changes.
Summary, Forecast, Historic Temps, and Random Facts use the shared rounded panel.
`yellowSourceLineCount` can color initial source paragraphs yellow, and optional
`colorRanges` can color other source paragraphs, including all their wrapped lines.
The renderer caches the most recent source text, one packed buffer of wrapped
text, and line offsets/lengths. Scrolling and repeated draws of unchanged text
reuse this layout without sanitizing, measuring, or allocating per-line strings.
Changing text or available width rebuilds the cache; blank paragraphs, long-word splitting, line
counts, and overflow indicators retain the same behavior.

### Random facts

Home shows a random fact just above the navigation buttons in a 340-pixel-wide
left area, using the built-in small font and up to three
left-aligned lines. Facts exceeding all three lines end with
an ellipsis. The weather word or alert shortcut retains its own area above it.
A fact is selected on Home entry (or when the first text arrives) and every
five minutes while Home remains visible. Selection can repeat the same fact.
Tap the fact to open Random Facts: weather appears first in cyan, followed by
history in white, life hack in yellow, and useless fact in pink.
The page shows the latest value of each feed in the Forecast
font, with loading or empty messages where needed. Tap the text to page through
overflow; Back returns to Home.
The main time, temperature, and calculated condition are stacked at the upper
left below the header. Home's hour has no leading zero; the shared header
clock keeps its existing format. Active alerts replace the condition with a
left-aligned alert shortcut.
The right side uses the same thermometer widget as Details: a 10–100 F
range, Fahrenheit and Celsius scales, and an apparent-temperature overlay.
On both pages, the bulb diameter is approximately 15% wider than the tube,
rounded to the nearest drawable pixel radius.
It reads `feed-avg` and `currenttemperatureapparent`, redraws only when these
values change, and shows `-- F` when the actual temperature is unavailable.
Text and fact redraws stay within the left column to preserve the thermometer.
Home also shows an 85-pixel wind dial centered on a brown circle with a
45-pixel radius (nominal 90-pixel diameter), starting five pixels below the
header. Its horizontal center is x=296, immediately left of the thermometer's
138-pixel-wide drawing panel starting at x=342. The thermometer tube and bulb
are centered at x=411; their drawing bounds do not overlap the wind background.
It has five-pixel ticks at N/E/S/W,
three-pixel diagonal ticks at NE/SE/SW/NW, and a cyan arrow
pointing toward the reported direction (N points up), and rounded whole-number
wind speed in mph at its center. The arrow reads the 16-point compass text in
`currentwinddirection`; speed comes from `currentwindspeed` (0–999 mph).
Missing or invalid speed displays `--`; missing or invalid direction omits
the arrow. Malformed values are logged. The dial redraws only when its feeds
change, and clock/temperature/condition redraws stop before it.
Home uses the smaller 18-point clock font only when the time would otherwise
extend into the circle.

Below the wind dial, Home shows the current pressure in whole hPa inside an
outlined arrow on a matching dark-purple background: up for rising, down for
falling, and double-ended for steady.
It reads `currentpressure` and `currentpressuretrend` and updates when either
changes. Missing or invalid pressure shows `--`; an unavailable or unrecognized
trend uses a plain box instead of an arrow. Invalid feed values are logged.

Below the condition, a black rounded widget with the shared panel outline shows the first three weather
entries from `pages4.om-weatherdesc4home` in their supplied colors. This Home
feed supplies the next three time slots without day separators, using the same
`wthr` and `clr` JSON fields as the Conditions page. Long entries are shortened
with an ellipsis. Loading, invalid, and empty data are shown explicitly.
The last downloaded value stays in memory when leaving Home and appears
immediately on return while the feed refreshes. It is not retained across a
restart, and the feed does not poll while Home is inactive.

Tap the Home wind dial, thermometer, barometer, or weather-description box to
open the corresponding Wind, Temperature, Barometer, or Conditions detail page.
Their Back buttons continue to return to Details.

Edit `FACT_FEEDS` in `src/adafruitio/random_facts.cpp` to change the source list.
It contains `pages.lifehacks`, `pages.todayfact`, `pages.uselessfacts`, and
`pages.weather-facts`. These feeds have no history: only their latest text is
used. They are polled every four minutes in the background, so other pages can
also call `chooseRandomFact(String &text)` without changing page subscriptions.
The weather feed supplies plain text every 150 seconds; polling does not follow
each producer update, and Home keeps its normal five-minute selection interval.
The helper chooses equally among cached, nonblank feeds and returns `false`
if none is available yet; it does not perform network requests.

To add a source, add its key to `FACT_FEEDS`, register it in both
`src/adafruitio/feed_catalog.cpp` and `src/adafruitio/feed_catalog.csv` with
`Periodic` refresh, and update `AIO_FEED_CAPACITY` in the manager header.
Rebuild/upload to apply edits.

`src/widgets/thermometer_widget.h` provides a resizable thermometer drawing
primitive. Configure its position, size, temperature range, colors, and
optional apparent-temperature fill in `ThermometerWidgetOptions`, then call
`drawThermometerWidget()` to render it. The default size fits a quarter-width
column between the standard header and navigation bar.

`src/widgets/line_chart_widget.h` provides a feed-independent line chart
(one or more series). Set the position, size, `minimumX`/`maximumX`, and
`minimumY`/`maximumY` in `LineChartWidgetOptions`, then pass an array of
`LineChartPoint` values to `drawLineChartWidget()`. Points must be ordered by
nondecreasing X (duplicate X values are allowed). Use `NAN` for a missing Y
reading to leave a gap rather than draw a zero. Empty data draws just the
chart background/grid/axes; a single in-range point is visible as a pixel.
It also provides bar, floating-range, precipitation, and multi-series line
combinations used by the daily history screens.
The shared history chart pages place their plots, summaries, and dates inside
the rounded content panel. Their panel fill and outline use `COLOR_PANEL_FILL`
and `COLOR_PANEL_OUTLINE` from `include/cyd_theme.h`.

The widget clips line segments at all four plot edges, preserves their slopes,
and never draws outside its rectangle. Axes, quarter-interval grid lines, point
markers, and colors are configurable. It redraws its rectangle on every call;
the calling page should redraw only when its data or options change. Invalid
options or data are logged and return `false` before any drawing. It does not
retain points, allocate a history buffer, or fetch feeds.
Enable `showYScale` to reserve a left gutter for numeric Y labels and ticks.
`yTickInterval` and `yLabelInterval` default to 5 and 10, respectively;
both are anchored at multiples of their interval, including negative values.
`yLabelDecimalPlaces` supports 0-3 decimal places and `labelColor` sets the
label color. Invalid, overly dense, or non-fitting scales are logged and
rejected before drawing. The scale uses the built-in font and restores the
standard default font, text size 2, and text color afterward; with the scale
disabled the widget does not change text settings. Titles and X labels remain
the containing page's responsibility.

```cpp
#include "widgets/line_chart_widget.h"

LineChartWidgetOptions chart;
chart.x = 10;
chart.y = 45;
chart.width = 300;
chart.height = 140;
chart.minimumX = 0;
chart.maximumX = 4;
chart.minimumY = 40;
chart.maximumY = 90;
const LineChartPoint points[] = {
    {0, 61}, {1, 63}, {2, 58}, {3, 66}, {4, 69},
};
if (!drawLineChartWidget(chart, points, sizeof(points) / sizeof(points[0])))
    Serial.println("Could not draw chart.");
```

X coordinates are `double` so Unix timestamps retain their resolution.
Callers can instead use sample positions `0` through `count - 1`, but must not
label these as hourly data. Timestamped retrieval and aggregation live in the
Adafruit IO manager, outside the widget; the Temperature, Barometer,
and Wind History pages and Wind Direction use that path.

To plot several lines on shared axes, pass an array of `LineChartSeries`
(`points`, `pointCount`, `color`) to `drawLineChartSeriesWidget()`. Series are
drawn in array order, each in its own color. If any series is invalid, the
call is rejected before anything is drawn. `drawLineChartWidget()` is the
single-series form and uses `options.lineColor`.

`drawBarChartWidget()` shares the same options and axes, using each point's X
as a bar center and a caller-supplied width in X units. The Y axis must start
at zero; values must be nonnegative (NaN omits a bar). Bars are clipped to the
plot, zero-height bars stay empty by default, and positive amounts smaller than
one pixel are drawn one pixel high. An optional `zeroBarHeight` draws zero values
as fixed-height markers in `zeroBarColor`, without changing their numeric values.

## Setup

1. Install [PlatformIO](https://platformio.org/).
2. Copy `include/credentials_template.h` to `include/credentials.h` (the
   configuration file is gitignored) and set:
   - WiFi SSID/password pairs in `wifiNetworks` (or use the touchscreen scanner).
   - `NTP_SERVER_1` and `NTP_SERVER_2`.
   - `TZ_STRING` to a POSIX time zone, such as `CST6CDT,M3.2.0,M11.1.0`.
   - `AIO_USERNAME` and `AIO_KEY` for Adafruit IO.
3. Build and upload with `pio run -t upload`; open the serial monitor at
   115200 baud.

Credential headers and their backups, `.env` files, private-key files, and
local VS Code settings are ignored by Git. Keep secrets out of other files:
ignore rules do not protect files that are already tracked.

Library and platform versions are pinned in `platformio.ini`.

## Adafruit IO feeds

`src/adafruitio/feed_catalog.csv` is the editable feed catalog. Its
`refresh_policy` column is `periodic`, `page_periodic`, or `on_demand`; periodic feeds specify
their cadence in `refresh_interval_minutes`, while on-demand feeds leave that
field blank. Keep the compiled definitions in `feed_catalog.cpp` synchronized
with catalog edits. `src/adafruitio/adafruitio_manager.*` handles active-page
polling. Use `adafruitIOManager` to call
`setActiveFeeds()` when a page is entered, then read cached values with
`getFeedValue()` and update times with `getFeedUpdatedAt()`. Values are fetched
over the HTTPS API and kept as `String`s so long alert text is not truncated.
Each catalog entry also indicates whether its value may exceed 45 characters,
so page layouts can plan for wrapping or scrolling. The polling task runs
independently of the display loop. Periodic feeds are refreshed at their
catalog interval even when their page is not active; on-demand feeds are
fetched when selected and retain their cached value until selected again.
Combined `pages.*` feeds use `page_periodic`: fetch immediately on entry and
at their catalog interval only while selected (one minute, except Clouds at
one hour). Their cached JSON is normally released on departure,
and in-flight responses for a departed page are discarded. This avoids keeping
all large history snapshots in RAM or polling them while other pages are open.
The Home outlook feed opts into `retainWhenInactive` in the compiled catalog
so its last value remains cached without changing its polling schedule.

For feeds with separate entries, `setFeedHistoryCount()` requests the latest
1-1000 entries and `getFeedValues()` reads them in newest-first order. History
uses the same background worker, request budget, and retry handling as single
values. Only the JSON value fields are retained, including full long text.
`getFeedHistoryEntry()` copies just the selected entry and returns the
available count under the same cache lock. Alert Details uses this instead
of copying the whole history on each refresh. An out-of-range selection
resets to the first entry; pending and empty histories remain distinct.

### Timestamped numeric history

`requestNumericHistory(feedKey, request)` starts one chart-history subscription,
independent of the latest-value cache and value-only alert history. The feed
must have a numeric catalog type. `NumericHistoryRequest` defaults to a rolling
86,400-second window, 3,600-second buckets, and `HistoryAggregation::Average`.
It also supports Minimum, Maximum, Latest, and CircularAverage (numeric bearings
in degrees, such as `currentwinddegrees`). Circular averages with cancelling
directions are undefined rather than an invented bearing.

Set `request.window` to `HistoryWindow::CompletedUtcDays` for whole recorded
dates ending at the device's local today's date encoded as UTC midnight,
excluding the local current date. This mode requires
86,400-second buckets and a whole number of days; the default remains Rolling.
Date-only totals stamped at midnight retain their recorded date rather than
being shifted into the previous date by local-time conversion.

`getNumericHistory(result, status)` returns the last complete result and a
Loading/Ready/Failed/Idle status. A successful empty window is different from a
failed retrieval. Refresh failures preserve the last complete result; partial
pages are never published. `cancelNumericHistory()` cancels further retrieval
and releases the completed cache; an in-flight response is discarded.

`requestNumericHistory(feedKeys, requests, count)` subscribes to up to
`MAX_NUMERIC_HISTORY_SERIES` (2) numeric feeds at once. All requests must use
the same window, alignment mode, and bucket size, but each can have its own aggregation. Series
are fetched one after another against the same fixed UTC window, and the
results are published together only after every series completes. A failure
keeps every previous result. `getNumericHistory(results, count, status)` reads
the results in request order; the single-result form returns the first series.

The existing background worker fetches `id`, `value`, and `created_at` in pages
of at most 100 records, filtering irrelevant JSON fields. Both UTC time filters
are fixed for the entire pagination run. The start filter includes a one-second
overlap, then local filtering enforces `[startUtc, endUtc)`. The worker extracts
only the opaque `before` cursor from the API's documented Link header, builds
subsequent requests against the same feed, and shares the existing rolling
request budget, TLS verification, HTTP 429 pause, and retry handling. Ordinary
feed polling runs between pages. It refreshes a completed chart window after
60 seconds and retries failed windows after 30 seconds, while subscribed.

`created_at` is parsed as UTC, with optional fractional seconds. Buckets are
anchored to Unix-epoch multiples of the requested interval, not the first
reading. Partial boundary buckets average their available readings normally.
Only IDs repeated in overlapping pages are deduplicated; distinct records with
equal values count normally. Each bucket retains count, sum, min, max, and latest
value/time (plus sine/cosine sums for circular mode). The result also retains raw
observed extrema and invalid-value counts. Empty buckets return NaN, preserving
gaps. Invalid numeric values are counted and logged; missing/malformed timestamps,
record IDs, JSON, or pagination cause a failed window, not apparent data loss.

Memory grows with bucket count and one bounded response page, not total sample
count. Limits are 512 buckets, a 31-day window, 256 pages per refresh, and 1,000
distinct records at one frontier millisecond for overlap deduplication. Exceeding
a retrieval limit is an explicit failure, never a silently truncated chart.
An unset system clock also fails rather than inventing a time window.
No SD-card storage is used yet; retrieval/aggregation and drawing are separate
so persistent storage can be added later. Local timezone conversion is for
labels only; UTC bucket identities remain distinct across DST changes.

`getFeedUpdatedAt()` remains the existing cache-fetch `millis()` value; it is
not the observation's `created_at` timestamp.

`Time` feeds (such as `days1sunrise`) hold UTC timestamps like
`2026-10-20T20:21:25Z`. `formatUtcTimestampLocal()` in `cyd_time.h` converts
them to local time using `TZ_STRING`, including daylight saving time, with an
optional `strftime` format (default `%I:%M %p`). It returns `--` if the value
can't be parsed.

`days1moonphase` arrives as camelCase (for example `waxingGibbous`).
`moonPhaseDisplayName()` in `cyd_helpers.h` converts it to display text such
as `Waxing Gibbous`, `Full Moon`, or `New Moon`.

Adafruit IO's per-minute rate limit applies to data writes, not reads. As a
safety ceiling against runaway polling, the manager still sends at most 60
requests per rolling minute. If Adafruit IO throttles with HTTP 429, all
requests pause for the
`Retry-After` period (60 seconds if none is given), and cached values remain
on screen. A failed fetch is retried after 30 seconds while the feed is
periodic or its page is open.

Due feeds for the active screen take priority over inactive background-periodic
feeds. Catalog order is preserved within each group, and background polling
continues whenever no active feed is due, including during a failed page's
retry wait. Navigation does not interrupt an HTTP request already in progress;
the active screen gets priority at the next request selection. Refresh
intervals, the shared request ceiling, and HTTP 429 pauses still apply.

A red dot to the left of the header clock marks active weather alerts. It
follows the periodic `alerts.nbr-alerts` feed: the dot shows when the count is above
zero and is hidden (header color) when the count is zero or not yet loaded.
While alerts are active, Home also shows a red "Active Alert" button between
the temperature and the navigation bar that opens the Alerts page.

Without an active alert, Home shows the current condition from
`currentconditioncode`, matching the first value on Snapshot. If that feed is
unavailable or empty, it shows `--`. Active alerts always replace the condition
with the existing tappable alert button.

The pressure-derived weather word remains available on Details > Barometer,
below the pressure table. It compares current pressure (`currentpressure`) with
the 24-hour forecast (`hours24pressure`), both in hPa. Rules are checked in order:

| Condition | Word |
|---|---|
| Pressure < 995 and trend < -2 | Stormy |
| Pressure < 1005 and trend > +2 | Clearing |
| Trend > +3 | Improving |
| Trend < -3 | Unsettled |
| Pressure > 1025 | Fair |
| Otherwise | Nice |

Missing, nonnumeric, nonfinite, or nonpositive pressure shows `--`; invalid
values are logged. This is a simple pressure outlook, not a description of
current rain or cloud cover.

Alerts shows the latest `alerts.headline-alert` paragraph followed by the active count
(for example, " - 2 Alerts"). Details fetches the newest `alerts.nbr-alerts` entries
from `alerts.weather-alerts`, one per page, newest first. Back and Next wrap through
the available entries; Alerts returns to the headline page. If fewer entries
are available than the reported count, the page notes this rather than making
up missing entries. Tap headline or detail text to page through long entries,
wrapping back to the beginning.

Full Alert shows the latest `alerts.big-alert` value without truncation, with Up and
Down paging through its wrapped text and Back returning to the headline.
Each alert view fetches its text when entered; a changed alert count also
requests fresh text and resets scrolling. When the count is zero or unavailable,
all three views show "No Current Alerts" instead of old cached alert text.
The API allows at most 1000 history entries in a request; a larger alert count
produces a logged error and an explanatory Details message, not a truncated list.

## Page Help

Tap the **i** indicator, or anywhere in the left third of the title bar, to
open Help. A white rounded panel covers approximately 80% of the content area,
leaving the title bar and bottom navigation visible. Help uses black text in
the same FreeSans9pt7b body font as Forecast. **More** and **Previous** page
through longer descriptions. **Close** restores the underlying page; touching
the bottom navigation dismisses Help and performs the usual navigation action.
Other touches are consumed while Help is open. Help is disabled during touch
calibration so the targets keep their normal behavior.

Edit the ASCII text blocks and screen lookup in
[`src/screens/screen_help_text.cpp`](src/screens/screen_help_text.cpp), then
rebuild and upload. Initial drafts cover Home, Forecast, Cloud Levels, WiFi
Setup and System; other pages have individual, explicitly unfinished descriptions
with their actual button lists. End every description with `Buttons:`, a line of
exactly ten dashes (`----------`), then one `BUTTON NAME: Brief description.`
line per button. Capitalize the entire button name; include conditional buttons
and alternative labels where appropriate.
Use blank lines between paragraphs. The text wraps and pages automatically;
no Markdown renderer, network service or filesystem is involved.

Help strings remain in flash. The overlay uses a 96-byte temporary line buffer
and a few retained pointers/offsets, not an image buffer or a copy of the page's
text cache. Closing Help repaints retained page state, including Forecast's
selected period and text scroll position. Covered-page rendering pauses while
Help is visible; feed polling, sensor readings, WiFi and background jobs continue.
The header clock and status indicators can still update.

## Example navigation

| Screen | Button 1 | Button 2 | Button 3 | Button 4 | Button 5 |
|---|---|---|---|---|---|
| Home | Now | Forecast | — | Details | System |
| Random Facts | Back | — | — | — | Home |
| Details | Back | — | — | — | Home |
| Weather Outlook | Back | Chart | — | — | Home |
| Hourly Conditions | Back | More/Up* | — | — | Home |
| Degree Days | Back | — | — | — | Home |
| Degree Days Summary | Back | Chart | — | — | Home |
| Precipitation | Back | Daily | — | Hourly | Home |
| Hourly Precipitation | Back | Daily | — | — | Home |
| Daily Precipitation | Back | — | — | Hourly | Home |
| Barometer | Back | Trend | Forecast | History | Home |
| Barometer History | Back | Forecast | — | Trend | Home |
| Barometer Trend | Back | Forecast | — | History | Home |
| Barometer Forecast | Back | Trend | — | History | Home |
| Wind | Back | Dir | Daily | Speed | Home |
| Wind Direction | Back | — | Daily | Speed | Home |
| Wind History | Back | Dir | — | Daily | Home |
| Daily Wind | Back | Dir | — | Speed | Home |
| Clouds | Back | — | Levels | — | Home |
| Cloud Levels | Back | — | — | — | Home |
| Temperatures | Back | Daily | Hourly | History | Home |
| Temperature History (72 hours) | Back | Daily | — | Hourly | Home |
| Daily Temperatures (28 days) | Back | Hourly | — | History | Home |
| Hourly Temperatures (24 hours) | Back | Daily | — | History | Home |
| Astronomical | Back | — | — | — | Home |
| AQI | Back | — | — | — | Home |
| Snapshot | Back | Summary | — | History | Home |
| Historic Temps | Back | — | — | — | Home |
| Summary | Back | More/Up* | — | Forecast | Home |
| Forecast | Back | Previous | Next | Today | Home |
| Alerts | Back | Details | — | Full Alert | Home |
| Alert Details | Back | Next | — | Alerts | Home |
| Full Alert | Back | Up | — | Down | Home |
| WiFi Status | Back | Refresh | Scan | — | Home |
| System | Back | Tools | WiFi | Beeps/Silent | Home |
| Tools | Back | Battery | Cali Temp | Cali TS | Home |

The new middle-slot links open the same pages as the existing chart-page
links. Back returns to the detail page when entered directly, preserving
the existing Back routes when entered from a chart.

Buttons keep a consistent position across screens. Summary shows the
`om-current` feed followed by the `pages.yesterday` temperature comparison;
its More button (*) appears only when the combined text needs more than 12
lines. More advances through the text and changes to Up on the last page,
which returns to the top. Summary's Forecast button opens the same 14 forecast
pages as Home's Forecast button. Forecast groups a daytime entry in yellow
with the following nighttime entry in white, separated by two blank lines.
A nighttime entry without a preceding day appears on its own. Night is detected
case-insensitively from "night" in the first two words, such as "Tonight",
"Overnight", or "Tuesday Night". An unmatched day also remains visible alone.
Previous and Next browse the groups across `nws.00`–`nws.13`, wrapping at either
end; Today returns to `nws.00`. The header counts forecast pages from 1.
When wrapping backward before earlier forecasts have loaded, the last page
number is estimated assuming unknown entries form day/night pairs.
Back returns to Home or Summary, whichever
opened Forecast. Loading and unavailable entries are shown
explicitly. When a group exceeds 12 lines, a small arrow appears at the bottom
right; tap the text to page down (it wraps to the top). Forecast loads
`nws.00`–`nws.04` when opened, then fetches nearby forecasts as needed.
Button 5 returns Home on
all screens except Home, where it opens System. The System screen has a
Refresh button in its upper-right area.
System's **Beeps** button toggles button-press beeps; while muted it is gray
and reads **Silent**. Beeps are on at startup and the setting is not saved.
Muting affects only button beeps, not other sounds. Tools has **Ping** and
**NTP** buttons at the upper right, opens battery history with **Battery**, and
opens touchscreen calibration with **Cali TS**. **Cali Temp** previews changes
of 0.1 F with + and -, and **Set** saves the offset across restarts. Leaving
without Set discards the preview. Battery's Back button returns to Tools.

Snapshot's **History** button opens **Historic Temps**, a text page using the
shared rounded panel and forecast font. It reads `pages4.p08-hist`, two double-quoted
CSV fields: the page title (for example `Historic Temps 11-28`) and the body
text. The body's embedded line breaks are kept and long lines wrap; when the
text needs more than 12 lines, the small arrow appears and tapping the text
pages down, wrapping back to the top. The feed is fetched on entry and
refreshed hourly while the page is open. A doubled quote (`""`) inside a field
decodes to one literal quote. Malformed payloads are logged and the last valid
page is retained; before the first value arrives the page shows `Loading...`.
Back returns to Snapshot and Home returns Home.

System shows the estimated **Battery Voltage** and charge percentage below the MAC address, sampled
when the page opens or **Refresh** is pressed. System also shows **Largest
Block**, the largest currently available contiguous
internal 8-bit heap allocation in KB, and **AIO Stack Free**, the minimum
unused feed-worker stack since startup in bytes (ESP32 FreeRTOS units).
The stack field shows **Not running** if the worker has not started.
These diagnostics, together with free/minimum heap, are sampled when System
is opened or its Refresh button is pressed; they do not poll the network.

System also shows the installed **Version** as `YYYY.MM.DD.N`: the current
Git commit's date and the number of commits reachable from it. PlatformIO
generates this at build time, so committing and syncing before a build updates
the version without a separate editing step. Rebuilding or syncing the same
commit does not change it, and uncommitted changes do not advance it. The
count is not a daily counter and may differ between branches; it is not a
globally unique identifier. A complete Git clone and Git on PATH are required
to build. A new version appears on the device only after uploading firmware.

Serial memory diagnostics are controlled by `CYD_MEMORY_DIAGNOSTICS` in
`platformio.ini`. They are currently disabled (`0`); set the build flag to `1`
to enable them during troubleshooting, then restore it to `0`.
At 115200 baud, `[MEM]` lines report uptime (`t`), feed/page or numeric screen
context, processing stage, cumulative elapsed milliseconds for that operation,
and free/minimum/largest internal 8-bit heap sizes in **bytes**. `min` is the
low-water mark since boot, not current free memory. Heap samples are
system-wide, so activity on the other core can affect them.

Download stages cover request start, HTTP headers/status, JSON decoding,
connection closure, response copying, return from the request (after local
TLS/JSON objects are destroyed), and cache publication. `response_bytes` is
the HTTP Content-Length, or `-1` if unknown; `bytes` on copy/request/publication
lines is decoded feed-text length. Snapshot stages cover cache copying,
parsing, and payload release. Chart stages cover point allocation, drawing,
and point release; their `bytes` field is point-buffer size. Other stages use
`bytes=0`. Unchanged snapshots/charts do not emit repeated processing logs.
Screen draw timings cover initial dispatch, not the asynchronous data wait;
feed request and chart timestamps show that separately. Feed keys and sizes
are logged, never credentials or payload contents. Logging adds some timing
overhead but uses no application `String` or heap buffer.

For a reproducible check, capture serial output from reboot, open Wind History
first, then visit forecasts, alerts, and the other history pages, returning Home
between passes. Repeat the same route and compare Home `draw-end` heap samples
and the wind feed's stages. Include the existing failure messages in the capture
to distinguish allocation/JSON failures, HTTP errors, and retry delays.

Details provides a two-column, five-row button grid in the left two-thirds
of the content area. The left column contains **Temperature**, **Barometer**, **Precipitation**,
and **Astronomical**, opening Temperatures, Barometer, Precipitation, and Astronomical,
respectively. The top-right **Wind** button opens Wind; **Clouds** directly
below it opens Clouds. The fourth-row **AQI** button opens Air Quality;
the slot above it is **Humidity**, opening the Humidity page.
The fifth row contains **Degree Days** on the left and **Conditions** on the right,
opening Degree Days Summary and Weather Outlook respectively. Only Back and Home
remain in the bottom navigation bar. The right third shows the
thermometer using `feed-avg` in red and `currenttemperatureapparent` in cyan,
on a 10 to 100 F scale. The tube is centered in its panel, with Fahrenheit
ticks on the left and Celsius ticks on the right (enabled by
`ThermometerWidgetOptions::showCelsiusScale`). Until a temperature is available it shows `-- F`
instead of a default reading.

**Conditions** reads the `pages4.om-weatherdesc` JSON array once per minute while
open. Each object's `wthr` text is drawn in its `clr` color, including day
separators. The first 12 entries appear on the left and the next 12 on the
right; long lines are shortened and `+ more` indicates additional entries.
Its **Chart** button opens Hourly Conditions, showing three 24-hour rows of
full-height bars colored from `pages4.dailyweatherdesc`. The descriptions in
the feed's summary appear in their supplied colors below the chart; More/Up
pages through them when needed. The chart feed refreshes hourly while open.
Invalid updates retain the last valid chart and mark it stale, as does data
older than two hours. Back returns to Weather Outlook.

**Degree Days** opens Degree Days Summary. The Summary table is shifted
15 pixels right, with a blank row before Month to Date and Past 30 Days to
separate the three time frames. Its **Chart** button opens Degree Days,
a 28-day chart from `pages.om-hdd` (refreshed
hourly while open). Red bars show heating degree days (HDD), blue bars cooling
degree days (CDD), and the white line shows the sum of `Historic_HDD` and
`Historic_CDD`. The divider marks the current local date; Back returns to Summary.
**Summary** shows a table of heating and cooling degree days for today, month
to date, and the past 30 days, each followed by its historic value. It reads
`pages.p09-hdd` every minute while open, displays one decimal place, and Back
returns to Details. Current rows are yellow; historic rows are white.

**Humidity** reads `pages4.p07-humid`: six humidity/dewpoint/temperature
triples for Current and 1, 2, 6, 12, and 24 hours, followed by six humidity
values for the day/night forecasts at one, two, and five days. The forecast
rows leave dewpoint and temperature blank. Rows alternate white and light gray.
The screen adds `%` to humidity values and leaves temperatures unlabeled.
The page feed refreshes every minute while the screen is open.
The **Hourly** button opens today's 24-hour chart from `pages.om-humid-avg`,
which supplies `relative_humidity_2m` and its `lower_bound`/`upper_bound`
one-standard-deviation range for each timestamped hour. The chart shows the
gray range behind a humidity line that is magenta through the current local
hour and green afterward. The feed refreshes every 30 minutes while open.
A full-height blue (`CYD_BLUE`) vertical line marks noon.
Its ordered records use local `YYYYMMDDHH` timestamps, with up to 24 readings
from one date, for example:

```json
{"ts":"2026112700","relative_humidity_2m":90.0,"lower_bound":58.6,"upper_bound":88.26,
 "avg_by_hour":73.43,"std_dev":14.83,"deviation":16.57}
```

Only the humidity and lower/upper bound fields are plotted; the producer's
`avg_by_hour`, `std_dev`, and `deviation` are ignored. Missing readings remain
gaps. Out-of-order/duplicate hours, mixed dates, malformed timestamps,
non-numeric plotted fields, or inverted bounds reject the snapshot atomically.
The Y scale fits the supplied values and bounds; humidity is labeled in percent.
Back returns to the Humidity table; Home returns Home.

```json
["76","34.1","41.1","79","34.2","40.3","81","34.2","39.5",
 "87","33.2","36.7","82","35.2","40.3","85","36.3","40.4",
 "83","75","84","70","92","89"]
```

**Clouds** reads only the latest `pages.om-sun` snapshot, fetched on entry and
refreshed hourly while open. The producer updates the feed every six hours.
The feed supplies 28 daily records covering 14 past days and
14 forecast days:

```json
[{"ts":"20261111","dld":10.43,"ssd":8.0,"pct_ss":76.72,"cc_mean":22.62,"cc_max":80.0,"cc_min":0.0}]
```

`ts` is a local calendar date (`YYYYMMDD`). On a fixed 0-100% scale, yellow
bars rise from zero to the supplied `pct_ss` (sunshine as a percentage of
daylight hours) and occupy 75% of each daily slot, leaving gaps between days.
A three-pixel cyan line overlays `cc_mean`, the supplied average daily cloud
cover percentage. The two series are independent; neither is calculated from
the other. `dld`, `ssd`, `cc_min`, and `cc_max` are ignored.
All supplied dates are shown, including forecasts, with actual first/last date
labels and a day count. The display does not sort, aggregate, or fill dates.
A dashed white vertical divider marks the start of today in local time,
with **Past** on its left and **Forecast** on its right. Today is included on
the forecast side. The divider follows the date, not the midpoint, and moves
at local midnight even if the feed has not changed. Its labels occupy a row
above the data; a label is omitted if its side is too narrow to fit. No divider
is drawn when today falls outside the supplied window or the clock is unavailable.
Null sunshine omits its bar, and null mean cloud cover breaks the line.
Zero sunshine has no bar height; zero cloud cover remains a real line reading.

Invalid dates, missing/non-numeric plotted fields, percentages outside 0-100,
unordered/duplicate dates, or snapshots exceeding 72 records are
logged and rejected atomically, retaining any previous data as stale.
An empty array shows no readings. Loading, memory-failure, retry, and offline
behavior use the shared snapshot-history page. Staleness uses feed receipt age
(two hours, or two polling intervals), not forecast dates. No raw numeric history is requested.
Back returns to Details; Home returns Home.

**Clouds > Levels** charts the `pages4.om-cloudlevels` snapshot containing the
past 12 hours and next 12 hours. The supplied range fills the chart, starting
at the first supplied hour rather than midnight, with endpoint labels and an
hour count matching the data (including 25 slots if both endpoints are supplied).
White bars show overall cloud cover; blue, green, and red three-pixel lines
show low, mid, and high cloud cover respectively, on a fixed 0-100% scale.
A yellow vertical line labeled **Now** marks the current local hour, near the center of the
past-12/next-12-hour window, and updates when the hour changes.
Timestamps use local `YYYYMMDDHH` calendar hours without time-zone shifts;
missing hours or null values leave gaps. The existing 72-slot safety limit
still applies. The feed is fetched
on entry and refreshed hourly while the page is open. Invalid updates retain
the previous chart marked Stale. Back returns to Clouds.

Barometer uses a monospaced three-column table with cyan **Time**, **Pressure**,
and **Trend** headers. Its rows show Current, 1 Hour, 2 Hours, 6 Hours, 12 Hours,
and 24 Hours using `pages.p04-baro`: six pressure/trend pairs in that order.
Pressure is in hPa;
unavailable values show `--`. Only changed rows are redrawn as feeds arrive.
Back returns to Details.

Precipitation uses only `pages.p02-precipitation`: 21 row-major chance/type/amount
values for 1 hour, 2 hours, 6 hours, 12 hours, 1 day, 2 days, and 5 days.
The former Precip 2 test page is now the main page; its duplicate button and
route have been removed. Chance retains its percent suffix, type its six-character
display limit, and amount its inches formatting. Malformed snapshots are logged
and show `--` across the table.

Precipitation has an **Hourly** button in navigation position 4. It opens
**Hourly Precipitation**, showing the latest `pages.om-hrlyprec` snapshot as three
dated rows, each spanning midnight to midnight in 24 hourly slots. Type 0
is a yellow baseline, rain is cyan, showers are magenta, and snow is white.
Black vertical lines mark each hour, with time labels every three hours.
For precipitation types, height represents probability from 0 to 100%, with a
minimum visible height of 50% of the row; the yellow baseline is independent
of probability. The date and hour are taken directly from the feed.
The page fetches on entry and refreshes hourly. It validates all 72 entries
before display; invalid updates retain the previous forecast marked **Stale**.
WiFi loss or a receipt older than two hours also marks it stale. Back returns
to Precipitation; Daily opens Daily Precipitation; Home returns Home.

Precipitation also has a **Daily** button in navigation position 2. It opens
**Daily Precipitation - 28 Days**, using only the latest `pages.om-precip` snapshot,
fetched on entry and refreshed hourly while the page is open. The producer
updates the feed every six hours. The supplied ordered local `YYYYMMDD` dates
cover 14 past days and 14 forecast days, including today; they are not sorted,
aggregated, or filled. Each bar spans 24 hours. The dry portion is olive green
for past days, yellow for today, and green for future days. The wet portion occupies
`precip_hours / 24` of the bar. Its stacked cyan rain, magenta showers and
white snow sections are proportional to `rain_sum`, `showers_sum` and
`snowfall_sum`, normalized against their sum. Snow is already water-equivalent.
If the hours are nonzero but the amounts are all zero (or any amount is null),
dark gray marks wet hours of unknown type; null hours leave a date blank.
The other feed fields are ignored.

The dashed divider marks local midnight at the start of today and moves when
the date changes, even without a new feed value. With no local clock the bars
remain cyan and the divider is omitted. Invalid dates, ordering, missing or
non-numeric fields, negative amounts, and hours outside 0-24 are rejected
atomically; the last valid data stays visible as stale. Back returns to
Precipitation, Hourly opens Hourly Precipitation, and Home returns Home.

Temperatures has an **Hourly** button in position 3 and a **Daily** button in
navigation position 2, alongside the
existing **History** button in position 4. Daily opens **Daily Temps - 28 Days**,
a floating bar chart using only the latest `pages.om-temp` snapshot.
Past bars are cyan, today's bar is yellow, and future bars are green.
Colors follow the local date at midnight along with the divider; if the clock
is unavailable, all bars remain cyan.
Daily, Temperature History, and Hourly include a dashed red horizontal line at
32 F. Their automatic Y ranges expand when needed to keep that freezing line
visible, without changing the displayed temperatures.
The feed contains `[{"ts":"20261111","t2m_min":47.42,"t2m_max":75.06,"at_min":45.04,"at_max":72.36}, ...]`,
with local `YYYYMMDD` dates and daily minimum/maximum Fahrenheit temperatures.
It shows all 28 supplied dates: 14 past days and 14 forecast days, including
today on the forecast side. Date-only labels are encoded as UTC midnight,
with actual first/last date labels and no leading empty window. Values are already
aggregated and ordered earliest to latest by the producer; the
display does not aggregate, sort, or fill them. Apparent temperatures
(`at_min` and `at_max`) are ignored. Supplied zeros are plotted as
real values. Each bar spans `t2m_min` to `t2m_max`, with 75% slot width and a
gap between dates. Negative temperatures
are supported; equal high/low values draw a one-pixel bar. Dates missing either
endpoint via explicit null are left blank, not treated as zero. Invalid dates,
missing/non-numeric fields, inverted ranges, unordered/duplicate dates, or snapshots
exceeding 72 records are logged and rejected atomically, retaining prior data as stale.
The summary shows the lowest low and highest high among paired
dates, and the footer counts paired dates. Both series are decoded atomically
from the same snapshot, with the shared loading, empty, stale, and cancellation
behavior. The feed is fetched on entry and refreshes hourly while active; no individual
temperature history feeds are requested. Staleness uses feed receipt age
(two hours, or two polling intervals), not forecast dates. Like Clouds, a dashed white vertical line
marks the start of today with **Past** on the left and **Forecast** on the right.
The divider moves at local midnight without requiring a feed change; it is
omitted outside the supplied window or when the clock is unavailable.
Labels sit above the data and are omitted on sides too narrow to fit.
Back returns to Temperatures, Home returns Home, and **History** in position 4
opens Temperature History. Temperature History has **Daily** in position 2
to switch back. Daily has **Hourly** in position 2; History has **Hourly**
in position 4. Sunshine and daylight feeds are not used by these pages.

**Hourly Temps** reads only the latest `pages.om-temp-avg` snapshot, fetched on
entry and refreshed every 30 minutes while active. It shows a local calendar day from
midnight to 24:00. The feed supplies up to 24 ordered, unique `YYYYMMDDHH`
timestamps on the same local date, for example:

```json
[{"ts":"2026111600","temperature_2m":39.42,"lower_bound":34.43,"upper_bound":50.82,"avg_by_hour":42.62,"std_dev":8.2,"deviation":-3.2}]
```

The **Temperature** line plots `temperature_2m` in Fahrenheit at each supplied
hour, thicker magenta through the current local-hour point and yellow afterward.
The color boundary advances each hour without requiring a feed revision.
A light-gray filled band behind it spans `lower_bound` to `upper_bound` for
each hourly slot, showing the producer's seven-day, one-standard-deviation
range. The bounds are used directly; `avg_by_hour`, `std_dev`, and `deviation`
are not plotted or recomputed. Temperatures may lie outside the band.
The Y scale includes all plotted values and the dashed red 32 F freezing line.
A full-height blue (`CYD_BLUE`) vertical line marks noon.

Wall-clock hours are encoded without timezone shifts so the axis remains
00:00–24:00 even on DST transition dates; the current hour uses the display's
local timezone. With no valid clock the line remains cyan and the page is stale.
Null temperature values break the line; null bounds omit only the affected
hour's band. Missing hours are not filled. Invalid dates, duplicate/unordered
hours, mixed dates, inverted bounds, missing/non-numeric plotted fields, or
more than 24 records are logged and rejected atomically, retaining prior data
as stale. Empty snapshots show an explicit no-readings message.
A receipt older than one hour, WiFi loss, or a snapshot for a different local
day also marks the chart stale. Back returns to Temperatures; Daily and History
switch directly to those charts; Home returns Home.

Barometer has a **History** button in navigation position 4. It opens
**Last 72 Hours**, a `pages.baro-line` chart that uses the same shared history
page as Temperature History (`screens/history_chart_page`), with the same
loading, empty, stale, and cancellation behavior. The snapshot contains
`[{"ts":"2026110513","baro":1013.09}, ...]`: local calendar hours and hourly
average hPa. It shows the newest 72 elapsed hours using the supplied values
without averaging or gap filling. The Y range is the observed
minimum minus 2 hPa through the observed maximum plus 2 hPa; label spacing
(1, 2, 5, 10, 20, or 50 hPa) is the finest that gives at most eight labels.
Blue vertical lines mark local noon; red vertical lines mark local midnight.
The upper-right legend identifies both colors on the 72-hour charts.
Back returns to Barometer; Home returns Home.

Barometer also has **Trend** in navigation position 2. It opens **Barometer
Trend**, using only the latest `pages.baro-trend` snapshot, refreshed once per
minute while active:

```json
[{"bucket":"2026-11-07-8","min":1022.16,"max":1023.03,"average":1022.7911111111111}]
```

The feed supplies about three days of ordered, unique three-hour buckets in
hPa. Bucket numbers use local time: 1 is midnight-3 AM, through 8 at 9 PM-midnight.
All supplied buckets are plotted (including a 25-bucket snapshot), without
aggregation, sorting, gap filling, or trimming to exactly 24 bars. At most 72
buckets are supported; larger or malformed snapshots are logged and rejected
atomically, retaining any previous valid chart as stale.
Each floating bar spans `min` to `max`, with a contrasting white tick at the
supplied `average`. Ranges greater than 1.5 hPa are orange; ranges greater than
0.8 through 1.5 hPa are yellow; ranges at or below 0.8 hPa are green.
Equal min/max values remain visible. Missing/non-numeric values, inverted ranges,
averages outside the range, invalid dates/bucket numbers, and unordered or
duplicate buckets reject the snapshot. An empty array shows no pressure buckets.
The Y scale fits the supplied extrema with 1 hPa padding, and the footer counts
bars. Loading, stale, offline, memory-failure, and recovery behavior use the
shared snapshot-history page; no raw numeric-history subscription is made.
Full-height blue (`CYD_BLUE`) lines mark local noon between buckets 4 and 5,
and red (`CYD_RED`) lines mark midnight between buckets 8 and 1. These lines
follow the timestamps as the Trend window moves.
**History** in position 4 opens the 72-hour graph, which now has **Trend** in
position 4 to switch back. Back returns to Barometer; Home returns Home.

Both Trend and History also have **Forecast** in position 2. It opens
**Barometer Forecast**, which uses the latest `pages.baro-forecasttrend`
snapshot, refreshed once per minute while active. It has the same bucket format,
validation, pressure bars, and stale behavior as Trend, and plots all supplied
three-hour buckets across the past and forecast days without trimming or
re-aggregating them. A dashed Past/Forecast divider marks the beginning of the
current local three-hour bucket and moves as time advances. The 72-bucket limit
also applies. The same noon and midnight lines stay fixed to the Forecast
snapshot's day boundaries. Back returns to the
chart from which Forecast was opened; Trend and History switch directly to
those charts, and Home returns Home.

Wind uses the same monospaced layout with cyan **Time**, **Dir**, **Speed**,
and **Gust** headers. Rows show Current, 1 Hour, 2 Hours, 6 Hours, 12 Hours,
24 Hours, and day/night forecasts for one, two, and five days (labeled
1D Day, 1D Night, 2D Day, 2D Night, 5D Day, and 5D Night).
`pages4.p03-wind` supplies twelve direction/speed/gust triples in that order;
rows alternate white and light gray text. Speed and gust are in mph. Missing
values show `--`, and only changed rows
are redrawn. Back returns to Details; Home returns to Home.

Wind has a **Dir** button in navigation position 2. It opens
**Wind Direction**, a compass dial plus a text panel covering a rolling 12-hour
window. `src/screens/wind_direction_screen.cpp` reads only
`pages.winddir-graphic`, a precomputed JSON snapshot. It does not request raw
history or calculate wind statistics on the CYD. The external `winddir.py`
producer retrieves `currentwinddegrees` and `currentwindspeed` over one shared
rolling window, handles pagination and duplicate IDs, and pairs independently
calculated circular-mean bearings and arithmetic-mean speeds in UTC-aligned
10-minute buckets. Missing or undefined pairs are skipped, not filled.
Partial edge buckets mean a window can contain up to 73 pairs.

- **12h avg** (red rim marker) is the speed-weighted vector mean: the bearing
  of the sum of speed × unit vector. Strong winds count more than light ones.
  It is undefined when all readings are calm or the winds cancel exactly.
- **Steady** is the resultant vector length divided by the total speed:
  100% means one constant direction, and near 0% means no prevailing direction.
- **Range** (yellow arc outside the rim) is the smallest arc that covers every
  bearing. It is found by removing the largest empty gap between bearings.
- The blue petals form a 16-point wind rose. Each petal's length is
  proportional to the number of buckets from that sector, relative to the
  busiest sector.
- Buckets with a mean speed below 1 mph count as calm and are excluded from
  all of the above. The status line shows the calm share.

The white arrow points into the wind, toward the bearing the wind comes from,
like a weather vane. It turns gray when the current speed is calm. The current
bearing supplied by the producer is the newest valid direction history sample,
falling back to the latest `currentwinddegrees` value for an empty valid history.
The current speed comes from the latest `currentwindspeed` value. These current
readings are independent, not timestamp-paired. Current speed is rounded before
the display's calm test, preserving the existing behavior.
The feed refreshes every minute while the page is open, and the dial redraws
only when displayed values change. Invalid updates retain the previous graphic
and log the validation error. WiFi loss, an invalid update, a receipt older than
ten minutes, or a producer window older than ten minutes show **Stale**.
Back returns to Wind, **Speed** opens the speed chart, and Home returns Home.

The `pages.winddir-graphic` feed value is a JSON object, for example:

```json
{"windowEndUtc":"2026-11-07T16:00:00Z","windowSeconds":43200,"bucketSeconds":600,"currentBearing":350,"currentSpeedMph":10,"hasAverage":true,"averageBearing":0,"steadiness":0.984807753,"rangeStart":350,"rangeSpan":20,"windySamples":2,"calmSamples":0,"sectorCounts":[2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]}
```

All fields are required. Current bearing/speed may be `null` when unavailable;
`averageBearing` must be `null` when `hasAverage` is false. Bearings are in
degrees from north, speed is mph, and steadiness is a fraction from 0 to 1.
`rangeSpan` runs clockwise from `rangeStart`. Sector counts are nonnegative
integers ordered N, NNE, NE, ENE, E, ESE, SE, SSE, S, SSW, SW, WSW, W, WNW,
NW, NNW, summing to `windySamples`. The display derives their maximum.
An all-calm or empty window has no average, zero steadiness/range, and zero
sector counts; calm buckets contribute only to `calmSamples`.

The external Python producer runs on the Raspberry Pi with Python 3.10+,
`requests`, an accurate system clock, and environment variables
`AIO_USERNAME` and `AIO_KEY`; do not embed credentials in source. Create the
`pages.winddir-graphic` feed in Adafruit IO before publishing. From the
directory containing `winddir.py`, PowerShell examples are:

```powershell
$env:AIO_USERNAME = "your-username"
$env:AIO_KEY = "your-api-key"
python winddir.py --once --dry-run  # Read inputs and inspect JSON; no write.
python winddir.py --once           # Publish once.
python winddir.py                  # Publish every 60 seconds; Ctrl+C stops.
python -B -m unittest -v test_winddir
```

Every successful cycle publishes one snapshot. Retrieval or pagination failures
are logged and do not overwrite the feed with partial or fabricated results.
The producer retains full-precision statistical bearings; the CYD rounds labels.

Wind's navigation position 4 is **Speed**. It opens
**Last 72 Hours**, a two-line chart using only `pages.wind-line`, for example
`[{"ts":"2026110513","speed":4.0,"gust":7.0}, ...]`. Local calendar hours
identify hourly average speed (cyan) and maximum gust (yellow), both in mph.
Both series use the newest 72 elapsed hours, hourly buckets, and shared axes.
Blue vertical lines mark local noon; red vertical lines mark local midnight.
The producer fills missing hours before publishing; the display does not.
Leading `null` values remain unplotted without discarding the other series.
The Y axis
starts at 0 mph and extends 2 mph above the highest value. The summary line
shows a colored legend with each series' min-max range. Both series are
validated and published together from one latest-value request. Back returns to Wind,
**Dir** opens Wind Direction, and Home returns Home.

Wind and Wind Direction's **Daily** button in position 3 and the Speed page's **Daily** button
open **Daily Wind - 28 Days**, using only
the latest `pages.om-wind` snapshot. It plots the supplied daily
`wind_speed_10m_mean` in cyan and `wind_gusts_10m_max` in yellow, in mph;
`wind_direction_10m_dominant` is ignored. Local `YYYYMMDD` dates and values
are plotted as supplied, without aggregation or gap filling. Null values leave
gaps independently, and zero is a reading. The date-based Past/Forecast
divider marks the start of today and moves at local midnight. The Y axis starts
at zero with 2 mph padding above the highest value. The feed is fetched on
entry and refreshed hourly; malformed or unordered snapshots retain the
previous chart as stale. **Dir** opens Wind Direction, **Speed** opens the
72-hour wind chart, Back returns to the page that opened Daily, and Home returns Home.

Temperatures uses the text-table layout for Temperature, Feels Like,
Apparent, Dew Point, Heat Index, and Wind Chill, in that order, from
`pages4.p01-temp`, under the CURRENTLY header. The right-hand column is headed
FORECAST, with a blank line separating both headings from their values.
Forecast labels are right-aligned, with values in a separate aligned column.
The hourly and daily forecast labels and values are cyan; the white DAILY MIN/MAX
heading separates the daily ranges from the hourly forecasts.
Feels Like and Apparent
labels are yellow, Heat Index and Wind Chill are pink, and the other labels
are cyan. Values start at x 140 and display whole degrees, such as
`61 F (16 C)`. Missing values show `-- F`. Back returns to Details. Both pages poll the feed cache
and redraw only when their displayed data changes.

The former Temps 2 test page is now the main Temperatures page; the duplicate
Details button and route have been removed. It subscribes only to `pages4.p01-temp`.
This feed is refreshed once per minute while active and contains one JSON array
of exactly 14 values: six current numeric readings, five numeric hourly forecasts
(1, 2, 6, 12, and 24 hours), then three daily min/max strings for days 1, 2, and 5.
For example, the day 1 string can be `"31.7 / 47.2 F"`. The six current
readings remain in the left table; hourly and daily forecasts appear in the
right-hand column. Missing data shows `-- F`; malformed snapshots are logged
and show placeholders rather than mixing partial values.
Back returns to Details. Daily opens the existing daily chart, whose Back button
returns to Temperatures.

Temperatures' **History** button opens **Last 72 Hours**, using only the latest value
of `pages.temp-line` rather than downloading raw `feed-avg` history. This feed
contains a JSON array of hourly averages, for example
`[{"ts":"2026110409","ftemp":62.6},{"ts":"2026110410","ftemp":63.6}]`.
`ts` is a local date/hour (`YYYYMMDDHH`) in the display's `TZ_STRING` timezone;
`ftemp` is that hour's average Fahrenheit temperature. The graph shows 72 elapsed
hours ending just after the newest supplied hour, with one point per available
hour. Older entries are discarded. Points use the
same scale, min/max summary, and local endpoint labels as the previous chart.
Vertical blue lines mark local noon and red lines mark local midnight.
The feed refreshes once per minute while active. Invalid snapshots are logged;
any last valid graph is retained and marked **Stale**. WiFi loss, a cache over two
minutes old, or a newest hour over two hours old also marks the graph stale.
Empty arrays show an empty-window message. Local timestamps cannot distinguish
the two fall-back hours, so an ambiguous hour uses standard time; nonexistent
spring-forward hours are rejected. Back returns to
Temperatures; Daily opens the existing daily chart; Home returns Home.

Snapshot-based charts use their catalog-configured refresh intervals (one,
30, or 60 minutes) while active. They cancel any raw-history job on entry,
decode each snapshot atomically, skip copying/rebuilding unchanged feed
revisions, and retain the last valid graph as **Stale** after malformed updates
or WiFi loss. Receipt-age and chart-window/date checks also mark stale data;
the receipt-age threshold is based on the feed's configured interval.
The producer supplies ordered, unique timestamps; the display does not sort,
deduplicate, aggregate, or invent readings. It plots the supplied values within
the requested window, leaving explicit nulls unplotted. JSON syntax, numeric
types, and chart timestamps are checked; malformed data is logged.

History decoding reads one JSON object at a time and retains at most 72 supplied
hourly readings per series or 30 daily readings, rather than building a JSON
document for the whole feed. Compact fixed-capacity chart storage avoids
throwing vector allocations. Checked staging/point allocations report
insufficient memory instead of aborting; a failed refresh retains the last valid
chart and retries after a subsequent feed poll. HTTPS buffers are released before
copying large responses, and a failed String copy is reported as a failure rather
than publishing an empty snapshot.

Leaving a combined-feed chart page releases its cached String buffer as well as its
history vector. ESP32 String assignment from an empty String retains capacity,
so page-cache eviction uses null-pointer assignment to release the allocation.
Active due feeds take priority over background polling without interrupting an
in-flight request. If navigation deactivates a page feed while its request is
in flight, the response is discarded. On-demand forecast/alert caching is
unchanged.

Astronomical shows Sunrise, Sunset, Daylight, Moonrise, Moonset, Moon Phase,
Illumination, Moon Age, Moon Angle, and the next four moon phases using
`pages4.p05-astro`, an array of twelve strings in sunrise, sunset, moonrise,
moonset, moon phase, illumination, moon age, moon angle, then four upcoming
phase strings (such as `New Moon: 12/08`) in date order. Times are already local clock strings such as
`6:23 AM`; moon phase is already a readable name such as `Waning Crescent`.
Missing values show
`--`. Sun labels are yellow and moon labels are cyan. Feeds are activated
when the page opens and the table redraws when displayed values change.
Back returns to Details; Home returns directly to Home.
Daylight is calculated from the sunrise and sunset clock values and displayed
as hours and minutes (`9:53` for `6:53 AM` to `4:46 PM`). Invalid sunrise/sunset
strings reject the snapshot with a logged error and show `--`.
The page uses two columns. Left values start at x=145. A blank row separates
Daylight from Moon Phase, which sits above Moonrise and Moonset. Another
blank row separates Moonset from Illumination, Moon Age, and Moon Angle.
The four upcoming phases are drawn at 25 px right of center (x=265), starting
on that blank row and continuing beside Illumination, Moon Age, and Moon Angle.
No date shares a row with the long Moon Phase name.

The **Air Quality (AQI)** page reads `pages.p06-aqi` on entry and every 30 minutes while open. Its text
array contains current AQI/category/`#RRGGBB` color, the data timestamp, today's
forecast AQI/category/color, then tomorrow's forecast AQI/category/color.
Any remaining strings are optional, already-labeled pollutant lines, displayed
in supplied order while they fit above navigation. Now, Today, and Tomorrow
appear in three colored rounded rectangles, with centered values and wrapped
categories below. Labels, AQI values, and categories use the same proportional
FreeSans 9pt body font as Temperatures. Pollutant lines also use this font,
left-aligned at x=20 with 19-pixel row spacing and measured ellipsis at the
right margin; the timestamp stays in the small system font. Longer
categories move the pollutant list down, showing only the lines that fit.
The feed timestamp appears in small text above navigation as
`hh:mm mm/dd/yyyy` (24-hour time, preserving the feed's timezone). All seven
sample pollutant lines still fit above it. Missing data shows
placeholders; malformed data is logged and marked invalid. Back returns to
Details; Home returns to Home.

**Weather outlook:** Home displays the current-condition feed, with active
  weather alerts taking precedence. The Barometer page derives a simple
  pressure descriptor from current and forecast pressure: Stormy, Clearing,
  Improving, Unsettled, Fair, or Nice.
