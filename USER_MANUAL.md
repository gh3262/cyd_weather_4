# Weather Display User Manual

This weather display provides up-to-date weather conditions and forecasts for the local eastern Shelby County TN and surrounding areas. Data is sourced from several weather service providers including Open Meteo, Apple Weatherkit, the National Weather Service Memphis office, etc. As such there may be small differences in some readings from screen to screen. WiFi is required to fetch the various data feeds. See the Initial Setup section for details to set up the wifi conection.

The weather display contains a rechargable LiPo battery. The batters will power the unit for about eight hours on a full charge. Battery charge indication is displayed in the upper right hand corner of the display by a colored dot as well as an LED indicator on the case. Plug the display in to a standard 5v USB charger to charge with the power switch turned on. Avoid letting the battery run completely out - charge or turn off when the charge indication is flashing red.

## Initial Setup - WiFi

When the display starts, it automatically looks for saved or configured WiFi
networks and attempts to connect. The display will continue starting normally,
but weather, clock, and other internet information cannot be updated until a
network connection is established.

If the initial WiFi connection fails, the **WiFi Status** page opens
automatically. This page shows the connection status and provides a **SCAN**
button. Tap **SCAN** to search for nearby 2.4 GHz networks. Use **PREV** and
**NEXT** if the networks fill more than one page, then tap the network you want
to use.

Open networks connect immediately. For a protected network, enter the WiFi
password using the touchscreen keyboard, then tap **CONNECT**. Use the keyboard
case and character buttons to enter letters or symbols, **SHOW/HIDE** to reveal
or mask the password, **CLEAR** to remove it, and **BACKSPACE** to delete the
last character. Tap **DONE** after a successful connection to return to WiFi
Status.

After a successful first connection, the network is saved in the display.
Subsequent starts prefer the most recently successful touchscreen network and
automatically reconnect. If setup cannot complete, tap **SCAN** to try again;
the most recent successful connection will not be replaced by a failed attempt.
You can tap **BACK** or **HOME** to leave WiFi Setup without changing the
current network. A WiFi connection is required before weather feeds and data
can be initialized and fetched.

## Using the Display

Tap buttons and weather widgets directly on the touchscreen. The display uses
the bottom navigation area for common controls and page-specific controls.
Button names are written in uppercase in this manual.

The glass screen is a resistive type of touch screen meaning it needs slight pressure to accept touch commands. Lightly use a stylus or fingernail to activate the buttons rather than excessive force with the soft part of the finger for best results. 

Beeps provide feedback on touches and other functions. These can be silenced in the SYSTEMS page by touching the BEEPS button. Touching it again will turn the beeps back on.

### Opening and Closing Help

Most screens that provide a pop-up Help text to explain the page contents and the purpose of each button. Tap the left third of the top title barto open a Help panel over the page.

- Tap **MORE** to display the next Help page.
- Tap **PREVIOUS** to return to the previous Help page.
- Tap **CLOSE** to close Help.
- You can also tap the bottom navigation area to dismiss Help.
- Touching outside the Help panel does not activate the underlying page.
- While Help is open, the current page state is preserved.

The Touch Calibration page does not provide an in-screen Help entry.

# Page Descriptions/Navigation

## Home

The Home page displays the current outdoor temperature, local display
temperature, current weather condition, wind, pressure, time, and a rotating fact.
The outdoor temperature is shown as the large yellow number. The orange number
is the temperature measured locally at the display.

Tap any Home weather widget to open its related page:

- The barometer widget shows atmospheric pressure and its trend shape.
- The wind widget shows wind speed and direction.
- The thermometer shows outdoor temperature with a red bar and feels-like
  temperature with a cyan bar.
- Tap the orange local temperature to open its history chart.

**Buttons**

- **NOW:** Open the current weather/Snapshot page.
- **FORECAST:** Open the Forecast page.
- **DETAILS:** Open the Details page.
- **SYSTEM:** Open the System page.
- **ACTIVE ALERTS:** Open weather alerts when the red alert button is shown.

### Local Temperature

The orange line plots up to 24 hours of local sensor readings in degrees F,
updating about once a minute. The current temperature appears in orange at the upper
right; `-- F` means the sensor reading is unavailable. Failed readings leave
gaps. Horizontal grid lines mark 5 F intervals, and the bottom of the temperature
scale is a multiple of 5 F. Exceptionally wide ranges use larger multiples of
5 F to keep the chart readable. History uses a fixed-size RAM buffer, with old
readings discarded after 24 hours, and is cleared on restart.
**BACK** and **HOME** return to Home.

## Current Weather

### Snapshot

The Snapshot page lists basic readings for temperature, wind, pressure, cloud
cover, precipitation, humidity, and other current conditions. Use **DETAILS**
for parameter-specific pages.

**Buttons**

- **BACK:** Return to Home.
- **SUMMARY:** Open the written weather summary.
- **DETAILS:** Open the Details page.
- **HISTORY:** Open historic temperatures for this date.
- **HOME:** Return to Home.

### Summary

The Summary presents a written overview of current conditions and outlook,
including a comparison of today's temperatures with yesterday's.

**Buttons**

- **BACK:** Return to Snapshot.
- **MORE / UP:** Page through long text or return to the beginning.
- **FORECAST:** Open Forecast.
- **HOME:** Return to Home.

### Forecast

The Forecast pairs daytime and nighttime periods when both are available.
Daytime text is yellow.

Use **PREVIOUS** and **NEXT** to change forecast periods. Tap **TODAY** to return
to the first forecast period. Tap long forecast text to read additional text
when available.

This forecast is from the National Weather Service office in Memphis, Tennessee
and includes seven days.

**Buttons**

- **BACK:** Return to Home or Summary, depending on which page opened Forecast.
- **PREVIOUS:** Show the previous forecast period.
- **NEXT:** Show the next forecast period.
- **TODAY:** Return to the first forecast period.
- **HOME:** Return to Home.

### Historic Temperatures

The Historic Temperatures page lists average temperature, record high, and
record low for the current date over approximately the past 70 years.

**Buttons**

- **BACK:** Return to Snapshot.
- **HOME:** Return to Home.

### Random Facts

The Random Facts page lists weather and other fact feeds. The latest weather
fact is cyan, history facts are white, life hacks are yellow, and useless facts
are pink.

**Buttons**

- **BACK:** Return to Home.
- **HOME:** Return to Home.

## Details

The Details page is the main directory for detailed weather pages.

**Buttons**

- **TEMPERATURE:** Open temperature readings.
- **WIND:** Open wind readings.
- **BAROMETER:** Open pressure readings.
- **CLOUDS:** Open cloud and sunshine pages.
- **PRECIPITATION:** Open precipitation pages.
- **HUMIDITY:** Open humidity pages.
- **ASTRONOMICAL:** Open sun, moon, and astronomical information.
- **AQI:** Open the Air Quality page.
- **DEGREE DAYS:** Open Degree Days Summary.
- **CONDITIONS:** Open Weather Outlook.
- **BACK:** Return to Home.
- **HOME:** Return to Home.

## Weather Outlook

### Outlook

The Weather Outlook starts with the current conditions and provides simple
text statements for upcoming periods. Repeated hours are skipped. An hour may
repeat every six hours when necessary to avoid long gaps. **+ MORE** is a
reference marker, not a link to additional hour forecasts.

**Buttons**

- **BACK:** Return to Details.
- **CHART:** Open the three-day Hourly Conditions chart.
- **HOME:** Return to Home.

### Hourly Conditions

The Hourly Conditions chart shows three days of hourly conditions. Each bar uses
the chart color for that hour, with matching descriptions below the chart.

**Buttons**

- **BACK:** Return to Weather Outlook.
- **MORE / UP:** Browse condition descriptions that do not fit on one page.
- **HOME:** Return to Home.

## Temperatures

The Temperatures page shows outdoor temperature, feels-like temperature,
apparent temperature, dew point, heat index, and wind chill.

- **Apparent Temperature:** How warm or cold the body perceives, considering
  air temperature, humidity, and wind.
- **Feels-Like Temperature:** How warm or cold it feels outdoors, considering
  weather conditions.
- **Heat Index:** How hot it feels when humidity combines with temperature.
- **Wind Chill:** How cold it feels when wind combines with low temperatures.

**Buttons**

- **BACK:** Return to Details.
- **DAILY:** Open Daily Temperatures.
- **HOURLY:** Open the Hourly Temperature chart.
- **HISTORY:** Open Temperature History.
- **HOME:** Return to Home.

### Temperature History

The chart plots temperatures in degrees Fahrenheit for the past 72 hours.
A red dotted horizontal line marks 32°F. Red and blue vertical lines mark
midnight and noon.

**Buttons**

- **BACK:** Return to Temperatures.
- **DAILY:** Open Daily Temperatures.
- **HOURLY:** Open the Hourly Temperature chart.
- **HOME:** Return to Home.

### Daily Temperatures

The chart shows daily low and high temperatures for 28 days: the prior two
weeks in cyan and the following two weeks in green. The dotted line separates
past readings from forecasts. The yellow bar represents today. The red dotted
line marks 32°F.

**Buttons**

- **BACK:** Return to Temperatures.
- **HOURLY:** Open the Hourly Temperature chart.
- **HISTORY:** Open Temperature History.
- **HOME:** Return to Home.

### Hourly Temperatures

The chart plots today's hourly temperatures against a gray band representing
one standard deviation from average hourly temperatures over the past seven
days. A dotted red line marks freezing. A blue line marks noon.

Actual temperatures are magenta and forecast temperatures are green. When the
line falls below or rises above the gray band, the temperature is unusually low
or high relative to recent history.

**Buttons**

- **BACK:** Return to Temperatures.
- **DAILY:** Open Daily Temperatures.
- **HISTORY:** Open Temperature History.
- **HOME:** Return to Home.

## Wind

The Wind page lists current and forecast wind direction, average wind speed,
and maximum gusts for each displayed period. Speeds are in miles per hour.

**Buttons**

- **BACK:** Return to Details.
- **DIR:** Open the Wind Direction graphic.
- **DAILY:** Open Daily Wind.
- **SPEED:** Open Wind Speed and Gust History.
- **HOME:** Return to Home.

### Wind Direction

The Wind Direction screen shows the wind direction over the past 12 hours.
The white arrow points toward the direction the wind is coming from. It turns
gray when the current wind is calm.

- **12h avg:** Speed-weighted average direction; stronger winds have more effect.
- **Steady:** Resultant direction length divided by total speed.
- **Range:** Smallest yellow arc containing all directions during the period.
- **Wind rose:** Light-blue 16-point plot whose petal lengths show relative
  frequency.
- Buckets below 1 mph are calm and excluded from the average, steadiness,
  range, and wind rose.

**Buttons**

- **BACK:** Return to Wind.
- **DAILY:** Open Daily Wind.
- **SPEED:** Open Wind Speed and Gust History.
- **HOME:** Return to Home.

### Wind History

The chart plots hourly average wind speed in cyan and maximum gusts in yellow
for the past 72 hours. Red and blue vertical lines mark midnight and noon.

**Buttons**

- **BACK:** Return to Wind.
- **DIR:** Open Wind Direction.
- **DAILY:** Open Daily Wind.
- **HOME:** Return to Home.

### Daily Wind

The chart plots average wind speed and gusts for 28 days: 14 past days and
14 forecast days. The dashed center line marks the current hour.

**Buttons**

- **BACK:** Return to the page that opened Daily Wind.
- **DIR:** Open Wind Direction.
- **SPEED:** Open Wind Speed and Gust History.
- **HOME:** Return to Home.

## Barometer

The Barometer page lists current and forecast pressure in hectopascals (hPa)
and the expected trend direction. Below the table, a cyan weather word gives a
simple outlook derived from current and 24-hour forecast pressure.

**Buttons**

- **BACK:** Return to Details.
- **TREND:** Open recent pressure trends.
- **FORECAST:** Open forecast pressure trends.
- **HISTORY:** Open pressure history.
- **HOME:** Return to Home.

### Pressure History

The chart plots pressure every hour for the past 72 hours. Horizontal lines
mark pressure classifications at 995, 1009, 1023, and 1035 hPa. Visible regions
are labeled Very Low, Low, Normal, High, or Very High. Red vertical lines mark
midnight and blue vertical lines mark noon.

**Buttons**

- **BACK:** Return to Barometer.
- **FORECAST:** Open Pressure Forecast.
- **TREND:** Open Pressure Trend.
- **HOME:** Return to Home.

### Pressure Trend

The chart groups the past 72 hours into three-hour blocks. The white line is
the average pressure in each block; the block top and bottom show the minimum
and maximum pressure.

- Green: small change
- Yellow: moderate change
- Orange: large change

**Buttons**

- **BACK:** Return to Barometer.
- **FORECAST:** Open Pressure Forecast.
- **HISTORY:** Open Pressure History.
- **HOME:** Return to Home.

### Pressure Forecast

The chart shows past and future pressure across 96 hours. The white dashed
vertical line marks the current time. Red and blue vertical lines mark midnight
and noon.

Three-hour blocks show average, minimum, and maximum pressure. Green, yellow,
and orange indicate small, moderate, and large pressure changes.

**Buttons**

- **BACK:** Return to the page that opened this forecast.
- **TREND:** Open Pressure Trend.
- **HISTORY:** Open Pressure History.
- **HOME:** Return to Home.

## Precipitation

The Precipitation table lists forecast probability, type, and amount in inches
for each period.

**Buttons**

- **BACK:** Return to Details.
- **DAILY:** Open the Daily Precipitation chart.
- **HOURLY:** Open Hourly Precipitation.
- **HOME:** Return to Home.

### Daily Precipitation

The chart shows precipitation probability and type for 28 days: the prior two
weeks and the following two weeks.

- Green: no precipitation expected; past days are dark green.
- Cyan: rain
- Magenta: showers
- White: snow

The height of each color represents the expected number of hours out of 24.

**Buttons**

- **BACK:** Return to Precipitation.
- **HOURLY:** Open Hourly Precipitation.
- **HOME:** Return to Home.

### Hourly Precipitation

The chart shows precipitation probability for every hour across the current day
and the following two days.

Rain is cyan, showers are magenta, and snow is white. A yellow line at the base
means no precipitation is expected for that hour.

**Buttons**

- **BACK:** Return to Precipitation.
- **DAILY:** Open Daily Precipitation.
- **HOME:** Return to Home.

## Humidity

The Humidity table lists current and forecast relative humidity values.
For the first 24 hours it also lists dew point and temperature.

Relative humidity is the percentage of saturation. Dew point is the temperature
at which the air becomes saturated and condensation begins. When dew point
equals air temperature, relative humidity is 100%.

**Buttons**

- **BACK:** Return to Details.
- **HOURLY:** Open the Hourly Humidity chart.
- **HOME:** Return to Home.

### Hourly Humidity

The chart plots today's relative humidity. Actual readings are magenta and
forecast readings are green. A blue vertical line marks noon.

The gray-shaded area shows the expected range based on one standard deviation
from the mean of the past seven days.

**Buttons**

- **BACK:** Return to Humidity.
- **HOME:** Return to Home.

## Clouds

The Clouds chart shows 28 days of cloud-cover and sunshine information.
Yellow bars show the percentage of daylight hours that were sunny. The magenta
line shows average cloud cover across the full 24-hour day.

**Buttons**

- **BACK:** Return to Details.
- **LEVELS:** Open 24-hour cloud cover by height.
- **HOME:** Return to Home.

### Cloud Levels

The chart shows overall cloud cover for the past 12 hours and next 12 hours.

- Blue: overall cloud cover
- White: low clouds
- Green: middle clouds
- Red: high clouds

Low clouds extend up to 6,500 feet, middle clouds range from 6,500 to 20,000
feet, and high clouds are above 20,000 feet. Values range from 0% (clear) to
100% (fully overcast). Missing readings leave gaps. The yellow Now line marks
the current local hour.

**Buttons**

- **BACK:** Return to Clouds.
- **HOME:** Return to Home.

## Degree Days

### Degree Days Summary

The Summary compares today's degree days with the 30-year baseline daily
average. It also summarizes accumulated degree days for the current month and
past 30 days.

A degree day is the difference between the daily mean temperature and a 65°F
base temperature. Heating degree days (HDD) accumulate below 65°F; cooling
degree days (CDD) accumulate above 65°F.

**Buttons**

- **BACK:** Return to Details.
- **CHART:** Open the Degree Days chart.
- **HOME:** Return to Home.

### Degree Days Chart

The chart shows daily degree days for 28 days: the previous two weeks and the
next two weeks.

- Red: HDD
- Blue: CDD
- White: 30-year baseline average

**Buttons**

- **BACK:** Return to Degree Days Summary.
- **HOME:** Return to Home.

## Air Quality

The Air Quality page shows current AQI and information for individual pollutants.
The Now, Today, and Tomorrow indicators use these categories:

- Green: Good
- Yellow: Moderate
- Orange: Unhealthy for sensitive groups
- Red: Unhealthy
- Purple: Very unhealthy
- Maroon: Hazardous

Individual pollutant concentrations are shown in micrograms.

**Buttons**

- **BACK:** Return to Details.
- **HOME:** Return to Home.

## Astronomical

The Astronomical page shows:

- Sunrise and sunset
- Hours and minutes of daylight
- Moonrise and moonset
- Current moon phase
- Moon illumination and age
- Dates of the next four moon phases

**Buttons**

- **BACK:** Return to Details.
- **HOME:** Return to Home.

## Weather Alerts

### Alert Headlines

The Alerts page gives a quick overview of the most urgent National Weather
Service alerts in the area.

**Buttons**

- **BACK:** Return to Home.
- **DETAILS:** Open individual alert details.
- **FULL ALERT:** Open the full text of the selected alert.
- **HOME:** Return to Home.

### Alert Details

Alert details are displayed as provided by the National Weather Service.

**Buttons**

- **BACK:** Show the previous alert, wrapping to the beginning if necessary.
- **NEXT:** Show the next alert, wrapping to the end if necessary.
- **ALERTS:** Return to the alert headlines.
- **HOME:** Return to Home.

### Full Alert

The Full Alert page shows the complete text and additional information for the
selected alert.

**Buttons**

- **BACK:** Return to alert headlines.
- **UP:** Scroll toward the beginning.
- **DOWN:** Scroll toward the end.
- **HOME:** Return to Home.

## System and Network

### System

The System page displays memory use, firmware size, and device information.

- **Free Heap:** Available working memory.
- **Min Heap:** Lowest free heap recorded since startup.
- **Largest Block:** Largest single allocation currently possible.
- **AIO Stack Free:** Available stack for retrieving data.
- **Uptime:** Time since the device was restarted.
- **Battery Voltage:** Current battery or charging voltage.
- **Version:** Firmware build date and version.

**Buttons**

- **REFRESH:** Update system information.
- **BACK:** Return to Home.
- **TOOLS:** Open Tools.
- **WIFI:** Open WiFi Status.
- **BEEPS / SILENT:** Toggle button sounds.
- **HOME:** Return to Home.

### WiFi Status

The WiFi Status page shows connection information, IP address, signal strength,
and connectivity checks.

**Buttons**

- **BACK:** Return to System.
- **REFRESH:** Run connectivity checks.
- **SCAN:** Open WiFi Setup and search for networks.
- **HOME:** Return to Home.

### WiFi Setup

Choose a network, enter its password if required, and tap **CONNECT**.
Successfully connected networks are saved for future use.

The keyboard provides uppercase and lowercase letters, numbers, printable
symbols, space, backspace, clear, and password reveal controls.

- **UPPER / LOWER:** Switch letter case.
- **123 / ABC:** Switch between symbols and letters.
- **SPACE:** Insert a space.
- **BACKSPACE:** Remove the previous character.
- **SHOW / HIDE:** Reveal or mask the password.
- **CLEAR:** Remove the entire password.
- **CONNECT:** Connect to the selected network.
- **DONE:** Return to WiFi Status after connecting.

**Buttons**

- **BACK:** Return to WiFi Status or leave the keyboard.
- **PREV:** Show the previous group of networks.
- **SCAN:** Search for networks again.
- **NEXT:** Show the next group of networks.
- **UPPER / LOWER:** Change letter case.
- **123 / ABC:** Change the keyboard character set.
- **SPACE:** Insert a space.
- **BACKSPACE:** Delete the last character.
- **SHOW / HIDE:** Reveal or mask the password.
- **CLEAR:** Remove the password.
- **CONNECT:** Connect to the selected network.
- **DONE:** Return to WiFi Status.
- **HOME:** Return to Home.

### Tools

The Tools page provides tools to calibrate the device and check status. 

The top of the screen shows ping time to the router and `google.com`, allowing a quick check of
local and internet connectivity. Click the Ping button to scan. RSSI shows current signal strength to the router.

Time shows that the devices's clock has been synched with the internet time. Pressing the NTP button will resynch in case the devices's internal clock has drifted. 

This page also shows the local (on the back of the box) temperature sensor's
actual reading, adjustment factor, and adjusted display value. The saved
adjustment applies to Home and the local temperature chart, including its
retained history. You calibrate the local sensor by adjusting the Adjustment Factor if it is not reading accurately. Tap **CALI TEMP**, then use **+** and **-** to preview 0.1 F changes. Tap
**SET** to save the adjustment across restarts and hide the controls. Leaving
without saving discards the preview. If saving fails, the controls remain
visible so you can retry.

**Buttons**

- **PING:** Test connections to the gateway and internet.
- **BACK:** Return to System.
- **NTP:** Synchronize the clock with network time.
- **BATTERY:** Open battery voltage and history.
- **CALI TEMP:** Open the temperature adjustment controls.
- **+ / -:** Increase or decrease the adjustment by 0.1 F.
- **SET:** Save the adjustment and close its controls.
- **CALI TS:** Start touchscreen calibration.
- **HOME:** Return to Home.

### Battery

The Battery page shows current voltage, estimated charge percentage, and
battery-voltage history since the display restarted. The chart is most useful
when the device is plugged in and the voltage line remains relatively level.

**Buttons**

- **BACK:** Return to Tools.
- **HOME:** Return to Home.

## Touch Calibration

Touch Calibration is available from **TOOLS** with **CALI TS**.

1. Hold a stylus steadily on the first target.
2. Continue holding for approximately one second.
3. Release and move to the next target.
4. Repeat for all four targets.

Short or unstable touches are rejected. Successful calibration limits are saved
on the device.
