#ifndef CLOUD_LEVELS_HISTORY_H
#define CLOUD_LEVELS_HISTORY_H

#include "screens/weather_snapshot_history.h"

inline const char *parseCloudLevelsHistory(
    const char *json, SnapshotHistoryResult results[],
    ArduinoJson::Allocator *allocator = nullptr)
{
    const SnapshotHistoryField fields[] = {
        {"cloud_cover", HistoryAggregation::Average},
        {"cloud_cover_low", HistoryAggregation::Average},
        {"cloud_cover_mid", HistoryAggregation::Average},
        {"cloud_cover_high", HistoryAggregation::Average},
    };
    std::unique_ptr<SnapshotHistoryResult[]> parsed(
        new (std::nothrow) SnapshotHistoryResult[4]);
    if (!parsed)
        return "insufficient memory for cloud levels staging";
    size_t count = 0;
    int64_t first = 0;
    int64_t last = 0;
    const char *validationError = nullptr;
    const char *error = visitSnapshotReadings(json, fields, 4, false,
        [&](int64_t timestamp, const double values[]) {
            if (validationError)
                return;
            if (count == SNAPSHOT_HISTORY_BUCKETS)
                validationError = "too many cloud level readings";
            else if (count && timestamp <= last)
                validationError = "cloud level hours must be ordered and unique";
            else if (count && timestamp >= first + static_cast<int64_t>(SNAPSHOT_HISTORY_BUCKETS) * 3600)
                validationError = "cloud level readings exceed hourly capacity";
            for (size_t s = 0; !validationError && s < 4; ++s)
                if (!std::isnan(values[s]) && (values[s] < 0 || values[s] > 100))
                    validationError = "cloud percentages must be between 0 and 100";
            if (validationError)
                return;
            if (!count)
            {
                first = timestamp;
                for (size_t s = 0; s < 4; ++s)
                    for (size_t i = 0; i < SNAPSHOT_HISTORY_BUCKETS; ++i)
                        parsed[s].buckets[i].startUtc = first + i * 3600;
            }
            const size_t slot = static_cast<size_t>((timestamp - first) / 3600);
            for (size_t s = 0; s < 4; ++s)
            {
                auto &result = parsed[s];
                auto &bucket = result.buckets[slot];
                bucket.startUtc = timestamp;
                bucket.latest = values[s];
                bucket.count = std::isnan(values[s]) ? 0 : 1;
                if (bucket.count)
                {
                    if (!result.sampleCount++)
                        result.minimum = result.maximum = values[s];
                    result.minimum = std::min(result.minimum, values[s]);
                    result.maximum = std::max(result.maximum, values[s]);
                }
            }
            last = timestamp;
            ++count;
        }, allocator, true);
    if (error || validationError)
        return error ? error : validationError;
    for (size_t s = 0; s < 4; ++s)
    {
        parsed[s].startUtc = count ? first : 0;
        parsed[s].endUtc = count ? last + 3600 : 0;
        parsed[s].bucketSeconds = 3600;
        parsed[s].aggregation = fields[s].aggregation;
        parsed[s].buckets.resize(count ? static_cast<size_t>((last - first) / 3600 + 1) : 0);
        results[s] = std::move(parsed[s]);
    }
    return nullptr;
}

#endif
