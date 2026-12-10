#include "screens/cloud_levels_history.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

static std::string record(int day, int hour, const char *overall = "50")
{
    char text[256];
    std::snprintf(text, sizeof(text),
                  "{\"ts\":\"202612%02d%02d\",\"cloud_cover\":%s,"
                  "\"cloud_cover_low\":10,\"cloud_cover_mid\":20,\"cloud_cover_high\":30}",
                  day, hour, overall);
    return text;
}

int main(int argc, char **argv)
{
    std::unique_ptr<SnapshotHistoryResult[]> result(new SnapshotHistoryResult[4]);
    std::string json = "[";
    for (int i = 0; i < 96; ++i)
    {
        if (i) json += ',';
        json += record(8 + i / 24, i % 24);
    }
    json += ']';
    assert(!parseCloudLevelsHistory(json.c_str(), result.get()));
    assert(result[0].buckets.size() == 96 && result[0].sampleCount == 96);
    assert(result[0].endUtc - result[0].startUtc == 96 * 3600);
    for (size_t i = 0; i < 96; ++i)
    {
        assert(result[0].buckets[i].startUtc == result[0].startUtc + static_cast<int64_t>(i) * 3600);
        assert(result[0].buckets[i].latest == 50 && result[1].buckets[i].latest == 10 &&
               result[2].buckets[i].latest == 20 && result[3].buckets[i].latest == 30);
    }
    assert(parseCloudLevelsHistory((json.substr(0, json.size() - 1) + "," + record(12, 0) + "]").c_str(),
                                   result.get()));
    assert(result[0].sampleCount == 96 && result[0].buckets[0].latest == 50);
    assert(parseCloudLevelsHistory(("[" + record(8, 0, "101") + "]").c_str(), result.get()));
    assert(parseCloudLevelsHistory(("[" + record(8, 0) + "," + record(8, 0) + "]").c_str(),
                                   result.get()));
    assert(parseCloudLevelsHistory(("[" + record(8, 0) + "," + record(12, 0) + "]").c_str(),
                                   result.get()));
    assert(result[0].sampleCount == 96);
    const std::string gaps = "[" + record(8, 0, "null") + "," + record(8, 2, "0") + "]";
    assert(!parseCloudLevelsHistory(gaps.c_str(), result.get()));
    assert(result[0].sampleCount == 1 && !result[0].buckets[0].count &&
           !result[0].buckets[1].count && result[0].buckets[2].count &&
           result[0].buckets[2].latest == 0);
    assert(result[1].sampleCount == 2 && !result[1].buckets[1].count);
    assert(!parseCloudLevelsHistory("[]", result.get()) && result[0].buckets.empty());

    if (argc > 1)
    {
        std::ifstream input(argv[1]);
        assert(input);
        std::string supplied((std::istreambuf_iterator<char>(input)),
                             std::istreambuf_iterator<char>());
        const size_t start = supplied.find('[');
        const size_t end = supplied.rfind(']');
        assert(start != std::string::npos && end != std::string::npos);
        supplied = supplied.substr(start, end - start + 1);
        assert(!parseCloudLevelsHistory(supplied.c_str(), result.get()));
        assert(result[0].sampleCount == 96 && result[0].buckets[0].latest == 0 &&
               result[1].buckets[29].latest == 100 &&
               result[2].buckets[25].latest == 97 &&
               result[3].buckets[10].latest == 91);
    }
    std::puts("Cloud levels parsing tests passed");
}
