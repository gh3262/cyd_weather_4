#include "screen_help.h"

// Edit these ASCII paragraphs and rebuild/upload. Blank lines separate topics.
// End each description with Buttons:, ten dashes, then NAME: description lines.
static const ScreenHelpText HOME_HELP = {
    "Home",
    R"(Current temperature, wind and pressure are displayed on this page. Outdoor temperature in degrees F is the large yellow numbers and the local temperature is shown in orange. Tap the orange local temperature to see up to 24 hours of history. Also on this page are the current weather condition, along with the time and an interesting fact. All of the weather widgets on the Home page are interactive. Tap a weather widget for its related page.

    The barometer widget shows the current atmospheric pressure and the shape indicates the current trend. The wind widget displays the current wind speed and direction. The thermometer widget displays the outdoor temperature with a red bar and the feels like temperatiure with a cyan bar. The conditions widget shows the next three weather changes.

Buttons:
----------
NOW: Go to the current weather page.
FORECAST: Go to the forecast page.
DETAILS: Go to the details page.
SYSTEM: Go to the system page.
ACTIVE ALERTS: Open weather alerts when the red alert button is shown.)",
};

static const ScreenHelpText LOCAL_TEMPERATURE_HELP = {
    "Local Temperature",
    R"(The orange line shows up to 24 hours of local sensor temperatures in degrees F. Horizontal grid lines mark 5 F intervals, or larger multiples of 5 for exceptionally wide ranges. The scale starts at a multiple of 5 F. The current reading appears in orange at the upper right, or -- F when unavailable. Readings are taken about once a minute; failed readings leave gaps. Older readings are discarded, and history is cleared on restart.

Buttons:
----------
BACK: Return to the Home page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText FORECAST_HELP = {
    "Forecast",
    R"(The forecast pairs daytime and nighttime periods when both are available. Daytime text is yellow.

Use Previous and Next to change periods. Today returns to the first forecast.

Tap long forecast text to read more. Closing Help keeps your period and reading position.

This information comes from the NWS office in Memphis, TN. There is a total of seven days of forecasts available.

Buttons:
----------
BACK: Return to Home or Summary, whichever opened Forecast.
PREVIOUS: Show the previous forecast period.
NEXT: Show the next forecast period.
TODAY: Return to the first forecast period.
HOME: Return to the Home page.)",
};

static const ScreenHelpText CLOUD_LEVELS_HELP = {
    "Cloud Levels",
    R"(Blue bars show overall cloud cover. White, green and red lines show low, middle and high level cloud cover.

Low clouds are up to 6500 feet, middle clouds are from 6500 to 20000 feet, and high clouds are above 20000 feet.

    All values are percentages, from 0% (no clouds) to 100% (completely overcast). Missing readings leave gaps.

The feed covers the past 12 hours and next 12 hours. The yellow Now line marks the current local hour.

The page refreshes hourly while open. Stale means the retained data may be out of date.

Buttons:
----------
BACK: Return to the Clouds page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIFI_HELP = {
    "WiFi Setup",
    R"(Choose a network, then enter its password and tap Connect. Successful connections are saved.

UPPER/lower and 123/ABC change the keyboard. Space inserts a space; Backspace removes the last character.

Show/Hide controls password visibility. Clear removes the whole password.

Help draft: add notes about supported networks here. Never put passwords in Help text.

Buttons:
----------
BACK: Return to WiFi Status, or rescan networks when leaving the keyboard.
PREV: Show the previous group of networks, when available.
SCAN: Search for nearby WiFi networks again.
NEXT: Show the next group of networks, when available.
UPPER/LOWER: Switch between uppercase and lowercase letters.
123/ABC: Switch between symbols and letters.
SPACE: Insert a space in the password.
BACKSPACE: Remove the last password character.
SHOW/HIDE: Reveal or mask the password.
CLEAR: Remove the whole password.
CONNECT: Connect to the selected network.
DONE: Return to WiFi Status after connecting.
HOME: Return to the Home page.)",
};

static const ScreenHelpText SYSTEM_HELP = {
    "System",
    R"(This page shows memory use, firmware size and device information. It helps you monitor the system's resource usage. 

Free Heap is available working memory. Min Heap is the lowest free heap since startup. Largest Block is the biggest single allocation currently possible. AIO Stack Free is the available stack space for retreiving data.

Uptime is the duration since the device was last restarted - also shows the time it last restarted. Battery Voltage indicates the current battery/charge level. The battery will last about 12 hours unplugged. 

Version shows the currently installed firmware version starting with the date of the build.

Buttons:
----------
REFRESH: Update the displayed system information.
BACK: Return to the Home page.
TOOLS: Open network tests, time sync and other tools.
WIFI: Open the WiFi Status page. You can change the network settings from here.
BEEPS/SILENT: Toggle button sounds. When touched it silences the button feedback, turns gray and indicates silent mode. Touch again to turn beeps back on.
HOME: Return to the Home page.)",
};

static const ScreenHelpText SNAPSHOT_HELP = {
    "Snapshot",
    R"(These are basic weather readings for the current conditions, including temperature, wind, barometric pressure, cloud cover, precipitation, humidity, and other relevant data. You can dig down into greater detail on the respective pages for each parameter using the Details button.

Buttons:
----------
BACK: Return to the Home page.
SUMMARY: Open the written weather summary.
DETAILS: Open the Details page.
HISTORY: Open Historic Temperatures for this date.
HOME: Return to the Home page.)",
};

static const ScreenHelpText HISTORIC_TEMPS_HELP = {
    "Historic Temps",
    R"(This page shows the historic temperatures for this date over the past 70 years. It lists the average temperature, record high and record low for this date.

Buttons:
----------
BACK: Return to the Snapshot page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText SUMMARY_HELP = {
    "Summary",
    R"(This screen provides a written summary of the current weather conditions and outlook. It highlights key weather events and trends in a concise format.

    It also compares today's temperatures to yesterday.

Buttons:
----------
BACK: Return to the Snapshot page.
MORE/UP: Page through long text or return to its beginning, when shown.
FORECAST: Open the Forecast page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText DETAILS_HELP = {
    "Details",
    R"(This page provides access to specific weather details for various parameters such as temperature, wind, barometric pressure, clouds, precipitation, humidity, and astronomical information. Each section contains detailed tables and summaries for the respective parameter.

Buttons:
----------
TEMPERATURE: Open the temperature table.
WIND: Open the wind table.
BAROMETER: Open the pressure table.
CLOUDS: Open the cloud and sunshine information pages.
PRECIPITATION: Open the precipitation table.
HUMIDITY: Open the humidity table.
ASTRONOMICAL: Open sun, moon and astronomical information.
AQI: Open the Air Quality page.
DEGREE DAYS: Open the heating and cooling degree-day summary.
CONDITIONS: Open the Weather Outlook page.
BACK: Return to the Home page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText OUTLOOK_HELP = {
    "Weather Outlook",
    R"(This page provides a weather description and outlook summary for the upcoming periods with simple text statements, starting with the current conditions. When a following hour is the same as the current hour it is skipped (but will repeat every 6 hours to avoid long gaps). The '+ more' is for reference and does not give access to additional hour forecasts. You'll just have to wait and see.

Buttons:
----------
BACK: Return to the Details page.
CHART: Open the three-day hourly conditions chart.
HOME: Return to the Home page.)",
};

static const ScreenHelpText CONDITIONS_CHART_HELP = {
    "Hourly Conditions",
    R"(This chart shows three days of hourly weather conditions. Each full-height bar uses the color supplied for that hour. The matching condition descriptions appear below the chart.

Buttons:
----------
BACK: Return to Weather Outlook.
MORE/UP: Browse the condition descriptions when they do not all fit.
HOME: Return to the Home page.)",
};

static const ScreenHelpText DEGREE_DAYS_HELP = {
    "Degree Days",
    R"(This screen is a chart of the daily Degree Days for 28 days (past two weeks plus next two weeks). Heating degree days (HDD) are shown in red and cooling degree days (CDD) are shown in blue. The white line represents the baseline average daily degree days for the past 30 years for comparison.

    Degree Days are calculated based on the difference between the daily mean temperature and a base temperature of 65 F (18 C). HDD accumulates when the mean temperature is below the base, and CDD accumulates when it is above the base.

Buttons:
----------
BACK: Return to the Degree Days Summary page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText DEGREE_DAYS_SUMMARY_HELP = {
    "Degree Days Summary",
    R"(This table summarizes the degree days for today with comparison to the baseline average daily degree days for the past 30 years.

    It also shows the accumulated degree days for the current month plus the past 30 days and allows comparison with historical averages.

Degree Days are calculated based on the difference between the daily mean temperature and a base temperature of 65 F (18 C). HDD accumulates when the mean temperature is below the base, and CDD accumulates when it is above the base.

Buttons:
----------
BACK: Return to the Details page.
CHART: Open the degree-day chart.
HOME: Return to the Home page.)",
};

static const ScreenHelpText PRECIPITATION_HELP = {
    "Precipitation",
    R"(This table lists forecasted precipitation probabilities for the listed time periods. The chance of precipitation, the type and the amount in inches is provided. 

Buttons:
----------
BACK: Return to the Details page.
DAILY: Open the daily precipitation chart.
HOURLY: Open hourly precipitation probabilities.
HOME: Return to the Home page.)",
};

static const ScreenHelpText PRECIPITATION_DAILY_HELP = {
    "Daily Precipitation",
    R"(This chart shows precipitation for 28 days (past two weeks plus next two weeks). Each bar represents the probability of the specific types of precipitation for that day. If no precipitation is expected the entire bar is green (dark green for past days). Each type of precipitation is color-coded within the bar: Rain is cyan, Showers are magenta, Snow is white. The relative height of each color is the expected number of hours out of 24 that that type of precipitation is expected.

Buttons:
----------
BACK: Return to the Precipitation page.
HOURLY: Open hourly precipitation probabilities.
HOME: Return to the Home page.)",
};

static const ScreenHelpText PRECIPITATION_HOURLY_HELP = {
    "Hourly Precipitation",
    R"(This screen shows the forecasted precipitation probabilities for each hour for three days (current plus 2) by each hour of the day (24 hour clock). The relative height of each colored bar represents the probability of precipitation within the selected time period with a baseline minimum so that if any precipitation is expected for that hour it is visible. If no precipitation is expected there is a yellow line at the base of the  hour. Rain is cyan, showers are magenta and snow is white.

Buttons:
----------
BACK: Return to the Precipitation page.
DAILY: Open the daily precipitation chart.
HOME: Return to the Home page.)",
};

static const ScreenHelpText BAROMETER_HELP = {
    "Barometer",
    R"(This screen shows the current and forcasted barometric pressure for future time periods. Pressure is listed in hPa (hectopascals) and the trend notes the expected direction of change at the time. 

Buttons:
----------
BACK: Return to the Details page.
TREND: Open recent pressure trends.
FORECAST: Open forecast pressure trends.
HISTORY: Open pressure history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText BAROMETER_HISTORY_HELP = {
    "Pressure History",
    R"(This chart plots the barometric pressure every hour over the past 72 hours (three days). The minimum and maximum pressure during the span is listed in the upper right hand corner of the chart. 
    
    Horizontal lines mark pressure classifications at 995, 1009, 1023 and 1035 hPa; visible regions are labeled Very Low, Low, Normal, High or Very High when space permits. 
    
    Vertical red (midnight) and blue (noon) lines denote the respective times for each day over the past 72 hours.

Buttons:
----------
BACK: Return to the Barometer page.
FORECAST: Open forecast pressure trends.
TREND: Open recent pressure trends.
HOME: Return to the Home page.)",
};

static const ScreenHelpText BAROMETER_TREND_HELP = {
    "Pressure Trend",
    R"(This chart plots the barometric pressure trend over the past 72 hours (three days). The chart groups three hour blocks and plots the average pressure within each block (white line). The top and bottom of each block indicates the minimum and maximum pressure within that block. Color coding of each block denotes the size of the change during the block - green for small changes, yellow for moderate changes, and orange for large changes. Larger changes indicate more significant pressure shifts portending unsettled or rapidly changing weather.

    The chart has red and blue vertical lines denoting noon (blue) and midnight (red) for each day. Horizontal lines mark pressure classifications at 995, 1009, 1023 and 1035 hPa; visible regions are labeled when space permits.
    The minimum and maximum pressure during the span is listed in the upper right hand corner of the chart.

Buttons:
----------
BACK: Return to the Barometer page.
FORECAST: Open forecast pressure trends.
HISTORY: Open pressure history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText BAROMETER_FORECAST_HELP = {
    "Pressure Forecast",
    R"(This chart plots the barometric pressure past and future trend over the 96 hours (four days). The white dashed vertical center line denotes the current time. Red (midnight) and blue (noon) vertical lines denote the respective times for each day.

    The chart groups three hour blocks and plots the average pressure within each block (white line). The top and bottom of each block indicates the minimum and maximum pressure within that block. Color coding of each block denotes the size of the change during the block - green for small changes, yellow for moderate changes, and orange for large changes. Larger changes indicate more significant pressure shifts portending unsettled or rapidly changing weather. Horizontal lines mark pressure classifications at 995, 1009, 1023 and 1035 hPa; visible regions are labeled when space permits.

    The minimum and maximum pressure during the span is listed in the upper right hand corner of the chart.

Buttons:
----------
BACK: Return to the page that opened this forecast.
TREND: Open recent pressure trends.
HISTORY: Open pressure history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIND_HELP = {
    "Wind",
    R"(This screen shows a table of current and forecasted wind details, specifically the direction the wind is coming from, the average wind speed and maximum wind gusts for each of the listed time periods. The wind speeds are listed in miles per hour (mph).

Buttons:
----------
BACK: Return to the Details page.
DIR: Open the wind direction graphic.
DAILY: Open the daily wind forecast.
SPEED: Open wind speed and gust history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIND_HISTORY_HELP = {
    "Wind History",
    R"(This chart plots hourly average wind speed (cyan) and maximum wind gusts (yellow) in miles per hour (mph) for the past 72 hours (three days). The range of wind speeds and gusts for the full 72 hours is printed in the upper left corner of the chart. Vertical red (midnight) and blue (noon) lines denote the respective times for each day.

Buttons:
----------
BACK: Return to the Wind page.
DIR: Open the wind direction graphic.
DAILY: Open the daily wind forecast.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIND_DAILY_HELP = {
    "Daily Wind",
    R"(This chart plots the hourly average wind speed (cyan) and maximum wind gusts (yellow) in miles per hour (mph). The chart covers 28 days, 14 days prior to today and 14 days following today. The dashed vertical center line denotes the current hour.

    The range of wind speeds and gusts for the full 28 days is printed in the upper left corner of the chart.

Buttons:
----------
BACK: Return to the page that opened Daily Wind.
DIR: Open the wind direction graphic.
SPEED: Open wind speed and gust history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIND_DIRECTION_HELP = {
    "Wind Direction",
    R"(This screen shows a graphical representation of the wind direction over the past 12 hours. The white arrow points into the wind, toward the bearing the wind comes from, like a weather vane. It turns gray when the current speed is calm.

The 12h avg (red rim marker) is the speed-weighted average direction. Strong winds count more than light ones.

Steady is the resultant wind direction vector length divided by the total speed: 100% means one constant direction, and near 0% means no prevailing direction.

Range (yellow arc outside the rim) is the smallest arc that covers every direction during the past 12 hours. 

The light blue petals form a 16-point wind rose. Each petal's length is proportional to the number of buckets from that sector, relative to the busiest sector. Buckets with a mean speed below 1 mph count as calm and are excluded from all of the above. The status line shows the calm share. 

Buttons:
----------
BACK: Return to the Wind page.
DAILY: Open the daily wind forecast.
SPEED: Open wind speed and gust history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText CLOUDS_HELP = {
    "Clouds",
    R"(This chart shows 28 days of cloud cover information, prior two weeks and forecast for the next two weeks. 

    The yellow bars indicate the percent of the daylight hours was sunny (keeping in mind this only accounts for daylight hours).

    The magenta line indicates average cloud cover percentage averaged over the entire 24 hour day. 

    So a day can be sunny during the daylight hours but still have significant cloud cover at night.

Buttons:
----------
BACK: Return to the Details page.
LEVELS: Open 24 hour cloud cover by cloud height.
HOME: Return to the Home page.)",
};

static const ScreenHelpText TEMPERATURES_HELP = {
    "Temperatures",
    R"(This page shows the different temperature readings for the current conditions including outdoor temperature, feels-like and apparent, dew point, heat index and wind chill on the left side of the screen. The right side displays forecasted temperatures.
    
Apparent Temperature: The temperature your body perceives, accounting for factors such as air temperature, humidity, and wind.

Feels-Like Temperature: An estimate of how warm or cold it feels outdoors compared to the actual air temperature, considering weather conditions.

Heat Index: How hot it feels when humidity is combined with air temperature. Higher humidity makes it harder for your body to cool itself through sweating.

Wind Chill: How cold it feels when wind is combined with low temperatures. Wind removes heat from exposed skin, making it feel colder than the actual temperature.


Buttons:
----------
BACK: Return to the Details page.
DAILY: Open daily low and high temperatures.
HOURLY: Open the hourly temperature forecast.
HISTORY: Open temperature history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText TEMPERATURE_HISTORY_HELP = {
    "Temperature History",
    R"(This chart plots the temperature in degrees F for the past 72 hours (3 days). The red dotted horizontal line designates freezing (32F). Vertical red (midnight) and blue (Noon).

Buttons:
----------
BACK: Return to the Temperatures page.
DAILY: Open daily low and high temperatures.
HOURLY: Open the hourly temperature forecast.
HOME: Return to the Home page.)",
};

static const ScreenHelpText TEMPERATURE_DAILY_HELP = {
    "Daily Temperatures",
    R"(This chart shows the daily low and high temperatures for  28 days - two weeks prior (cyan) and forecast for the next two weeks (green). The vertical white dotted line separates the past fromt the forecast and the yellow bar is today. Each bar represents a single day, the bottom being the daily low and the top being the daily high. The red dotted line designates freezing (32F). The high and low for the 28 day span is shown in the top left corner of the chart.

Buttons:
----------
BACK: Return to the Temperatures page.
HOURLY: Open the hourly temperature forecast.
HISTORY: Open temperature history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText TEMPERATURE_HOURLY_HELP = {
    "Hourly Temperatures",
    R"(This chart plots today's hourly temperatures in degrees F (line) against the range of one standard deviation of he average hourly temperatures for the past seven days (gray band). The red dotted line designates freezing (32F).

    The blue vertical line denotes noon. The line color denotes actual versus forecasted temperatures, with the actual temperatures plotted in magenta and forcasted temperatures plotted in green. 

    The gray band represents the expected range of temperatures based on the past seven days. Therefore when the line falls below the band, it indicates temperatures are unusually low, and when it rises above the band, it indicates temperatures are unusually high.

Buttons:
----------
BACK: Return to the Temperatures page.
DAILY: Open daily low and high temperatures.
HISTORY: Open temperature history.
HOME: Return to the Home page.)",
};

static const ScreenHelpText ASTRONOMICAL_HELP = {
    "Astronomical",
    R"(This page displays astronomical information such as sunrise, sunset, and the hours:minutes of daylight. It also shows moonrise, and moonset times, as well as the current phase of the moon.

    Additionally for the moon, it provides information on its illumination and age. To the right of this information are the dates of the future four upcomming moon phases.

Buttons:
----------
BACK: Return to the Details page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText AQI_HELP = {
    "Air Quality",
    R"(This page displays the current air quality index (AQI) and related information, helping you understand the level of air pollution in your area. It provides details on various pollutants and their concentrations, Along the top are color-coded indicators representing the overall air quality level for Now, Today and Tomorrow. Green is good, yellow is moderate, orange is unhealthy for sensitive groups, red is unhealthy, purple is very unhealthy, and maroon is hazardous.

    On the bottom of the page, detailed information about individual pollutants is provided, including their concentrations and potential health impacts. All concentrations are given in micrograms, and the health impacts are based on established guidelines.

Buttons:
----------
BACK: Return to the Details page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText ALERTS_HELP = {
    "Alerts",
    R"(Headline alert for any current National Weather Service (NWS) alerts in your area. This page provides a quick overview of the most urgent weather warnings and advisories.

Buttons:
----------
BACK: Return to the Home page.
DETAILS: Open individual alert details.
FULL ALERT: Open the full alert text.
HOME: Return to the Home page.)",
};

static const ScreenHelpText ALERT_DETAILS_HELP = {
    "Alert Details",
    R"(Details for current alert(s) are displayed on this page as provided by the National Weather Service (NWS).

Buttons:
----------
BACK: Show the previous alert, wrapping at the beginning.
NEXT: Show the next alert, wrapping at the end.
ALERTS: Return to the alert headlines.
HOME: Return to the Home page.)",
};

static const ScreenHelpText FULL_ALERT_HELP = {
    "Full Alert",
    R"(Longer form details of the selected alert are displayed on this page, including the full text and any additional information provided by the National Weather Service (NWS).

Buttons:
----------
BACK: Return to the alert headlines.
UP: Scroll toward the beginning of the alert.
DOWN: Scroll toward the end of the alert.
HOME: Return to the Home page.)",
};

static const ScreenHelpText WIFI_STATUS_HELP = {
    "WiFi Status",
    R"(Detailed information about the current WiFi status is displayed on this page, including connectivity checks, IP address, signal strength, etc. Clicking the REFRESH button will run connectivity checks and update the results.

Buttons:
----------
BACK: Return to the System page.
REFRESH: Run connectivity checks and update the results.
SCAN: Open WiFi Setup and search for networks.
HOME: Return to the Home page.)",
};

static const ScreenHelpText TOOLS_HELP = {
    "Tools",
    R"(The Tools page provides tools to calibrate the device and check status.

The top of the screen shows ping time to the router and google.com, allowing a quick check of local and internet connectivity. Tap Ping to scan. RSSI shows current signal strength to the router.

Time shows that the device's clock has been synced with internet time. Press NTP to resync if the internal clock has drifted.

The local temperature sensor on the back of the box shows its actual reading, adjustment factor, and adjusted display value. The saved adjustment applies to Home and the local temperature chart, including its retained history.

If the sensor is not reading accurately, tap Cali Temp, then use + and - to preview 0.1 F changes. Tap Set to save the adjustment across restarts and hide the controls. Leaving without saving discards the preview. If saving fails, the controls remain visible so you can retry.

Buttons:
----------
PING: Test connections to the gateway and internet.
BACK: Return to the System page.
NTP: Synchronize the clock with network time.
BATTERY: Open battery voltage and history.
CALI TEMP: Open the temperature adjustment controls.
+ / -: Increase or decrease the adjustment by 0.1 F.
SET: Save the adjustment and close its controls.
CALI TS: Start touchscreen calibration.
HOME: Return to the Home page.)",
};

static const ScreenHelpText BATTERY_HELP = {
    "Battery",
    R"(This chart displays the current battery voltage and its history over time since the display was restarted. It helps monitor the battery's health and performance. When plugged in the line should be relatively level. 

    Current voltage is shown in the upper left corner of the chart.

    Charge percentage is displayed alongside the voltage to give a quick overview of the battery's state of charge.

Buttons:
----------
BACK: Return to the Tools page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText HUMIDITY_HELP = {
    "Humidity",
    R"(This table lists the current and forecasted relative humidity values for the listed future time periods. For the first 24 hours it also lists the dew point temperature in degreed F as well as the thermometer temperature. 
    
    Relative humidity measures how close the air is to being saturated with water vapor, expressed as a percentage, while dew point is the temperature at which the air becomes saturated and condensation begins. When the dew point equals the air temperature, the relative humidity is 100% and condensation occurs.

Buttons:
----------
BACK: Return to the Details page.
HOURLY: Open the hourly humidity forecast.
HOME: Return to the Home page.)",
};

static const ScreenHelpText HUMIDITY_HOURLY_HELP = {
    "Hourly Humidity",
    R"(This chart plots the hourly relative humidity for today (line). Actual readings are magenta and forcasted readings are green. The blue vertical line denotes noon.
The chart also plots the expected humidity range based on one standard deviation from the mean of the past seven days (gray-shaded area).

Buttons:
----------
BACK: Return to the Humidity page.
HOME: Return to the Home page.)",
};

static const ScreenHelpText RANDOM_FACTS_HELP = {
    "Random Facts",
    R"(The latest weather fact appears first in cyan, followed by history in white, a life hack in yellow and a useless fact in pink.

Buttons:
----------
BACK: Return to the Home page.
HOME: Return to the Home page.)",
};

const ScreenHelpText *screenHelpText(Screen screen)
{
    switch (screen)
    {
    case SCREEN_HOME: return &HOME_HELP;
    case SCREEN_SNAPSHOT: return &SNAPSHOT_HELP;
    case SCREEN_HISTORIC_TEMPS: return &HISTORIC_TEMPS_HELP;
    case SCREEN_SUMMARY: return &SUMMARY_HELP;
    case SCREEN_FORECAST: return &FORECAST_HELP;
    case SCREEN_DETAILS: return &DETAILS_HELP;
    case SCREEN_8_HOUR_OUTLOOK: return &OUTLOOK_HELP;
    case SCREEN_CONDITIONS_CHART: return &CONDITIONS_CHART_HELP;
    case SCREEN_DEGREE_DAYS: return &DEGREE_DAYS_HELP;
    case SCREEN_DEGREE_DAYS_SUMMARY: return &DEGREE_DAYS_SUMMARY_HELP;
    case SCREEN_PRECIPITATION: return &PRECIPITATION_HELP;
    case SCREEN_PRECIPITATION_DAILY: return &PRECIPITATION_DAILY_HELP;
    case SCREEN_PRECIPITATION_HISTORY: return &PRECIPITATION_HOURLY_HELP;
    case SCREEN_BAROMETER: return &BAROMETER_HELP;
    case SCREEN_BAROMETER_HISTORY: return &BAROMETER_HISTORY_HELP;
    case SCREEN_BAROMETER_TREND: return &BAROMETER_TREND_HELP;
    case SCREEN_BAROMETER_FORECAST_TREND: return &BAROMETER_FORECAST_HELP;
    case SCREEN_WIND: return &WIND_HELP;
    case SCREEN_WIND_HISTORY: return &WIND_HISTORY_HELP;
    case SCREEN_WIND_DAILY: return &WIND_DAILY_HELP;
    case SCREEN_WIND_DIRECTION: return &WIND_DIRECTION_HELP;
    case SCREEN_CLOUDS: return &CLOUDS_HELP;
    case SCREEN_CLOUD_LEVELS: return &CLOUD_LEVELS_HELP;
    case SCREEN_TEMPERATURES: return &TEMPERATURES_HELP;
    case SCREEN_TEMPERATURE_HISTORY: return &TEMPERATURE_HISTORY_HELP;
    case SCREEN_TEMPERATURE_DAILY: return &TEMPERATURE_DAILY_HELP;
    case SCREEN_TEMPERATURE_HOURLY: return &TEMPERATURE_HOURLY_HELP;
    case SCREEN_ASTRONOMICAL: return &ASTRONOMICAL_HELP;
    case SCREEN_AQI: return &AQI_HELP;
    case SCREEN_ALERTS: return &ALERTS_HELP;
    case SCREEN_ALERT_DETAILS: return &ALERT_DETAILS_HELP;
    case SCREEN_FULL_ALERT: return &FULL_ALERT_HELP;
    case SCREEN_WIFI_STATUS: return &WIFI_STATUS_HELP;
    case SCREEN_WIFI_SETUP: return &WIFI_HELP;
    case SCREEN_SYSTEM: return &SYSTEM_HELP;
    case SCREEN_TOOLS: return &TOOLS_HELP;
    case SCREEN_BATTERY: return &BATTERY_HELP;
    case SCREEN_TOUCH_CALIBRATION: return nullptr;
    case SCREEN_HUMIDITY: return &HUMIDITY_HELP;
    case SCREEN_HUMIDITY_HOURLY: return &HUMIDITY_HOURLY_HELP;
    case SCREEN_RANDOM_FACTS: return &RANDOM_FACTS_HELP;
    case SCREEN_LOCAL_TEMPERATURE: return &LOCAL_TEMPERATURE_HELP;
    default: return nullptr;
    }
}
