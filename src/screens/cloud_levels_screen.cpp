#include "app.h"
#include "screens/snapshot_history_page.h"

static const HistoryChartSeries CLOUD_LEVEL_SERIES[] = {
    {"pages4.om-cloudlevels", HistoryAggregation::Average, CYD_WHITE, "Overall"},
    {"pages4.om-cloudlevels", HistoryAggregation::Average, CYD_BLUE, "Low"},
    {"pages4.om-cloudlevels", HistoryAggregation::Average, CYD_GREEN, "Mid"},
    {"pages4.om-cloudlevels", HistoryAggregation::Average, CYD_RED, "High"},
};

static HistoryChartScale cloudLevelsScale(double, double)
{
    return {10, 20};
}

static HistoryChartPage cloudLevelsPage()
{
    return {
        "Cloud Levels", CLOUD_LEVEL_SERIES, 4, 96U * 3600U, 3600,
        "96 hours", " %", 0, 0, true, cloudLevelsScale, HistoryChartStyle::CloudLevels,
    };
}

void refreshCloudLevelsResults()
{
    refreshSnapshotHistoryPage(cloudLevelsPage());
}

void drawCloudLevelsScreen()
{
    drawSnapshotHistoryPage(cloudLevelsPage(), "pages4.om-cloudlevels", nullptr);
}

void enterCloudLevelsScreen()
{
    state.currentScreen = SCREEN_CLOUD_LEVELS;
    drawCurrentScreen();
}

void handleCloudLevelsTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterCloudsScreen();
}
