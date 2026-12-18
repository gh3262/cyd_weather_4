#include "screens/temperature_page_values.h"

#include <cstdio>
#include <cstdlib>

static size_t checks = 0;

static void check(bool condition, const char *message)
{
    ++checks;
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

int main()
{
    TemperaturePageValues values = {};
    check(!parseTemperaturePageValues(
        "[49.7,44.650000000000006,40.3,37.35,49.0,44.2,"
        "50.7,49.6,41.6,34.9,46.8,"
        "\"31.7 / 47.2 F\",\"29.8 / 51 F\",\"47.3 / 60.2 F\"]", values),
        "parse supplied temperature and forecast feed");
    check(values.numeric[0] == 49.7f && values.numeric[5] == 44.2f &&
          values.numeric[6] == 50.7f && values.numeric[10] == 46.8f,
          "preserve current and hourly positions and numeric precision");
    check(strcmp(values.daily[0].data(), "31.7 / 47.2 F") == 0 &&
          strcmp(values.daily[1].data(), "29.8 / 51 F") == 0 &&
          strcmp(values.daily[2].data(), "47.3 / 60.2 F") == 0,
          "preserve day 1, 2 and 5 min/max strings");
    check(!parseTemperaturePageValues(
        " [ -10, 0, 1, 2.5, 3e1, 32, 1, 2, 3, 4, 5,"
        "\"a\",\"b\",\"c\" ] ", values) &&
          values.numeric[0] == -10 && values.numeric[4] == 30,
          "accept whitespace, integers, negative values, zero, and exponent notation");

    for (const char *invalid : {
        "", "not JSON", "[1,2,3", "[]", "[1,2,3,4,5]", "[1,2,3,4,5,6,7]",
        "{\"0\":1}", "\"[1,2,3,4,5,6]\"", "[1,2,3,4,5,null]",
        "[1,2,3,4,5,\"6\"]", "[1,2,3,4,5,true]", "[1,2,3,4,5,{}]",
        "[1,2,3,4,5,[]]", "[1,2,3,4,5,1e100]", "[1,2,3,4,5,NaN]",
        "[1,2,3,4,5,Infinity]",
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\"]",
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\",\"c\",\"d\"]",
        "[1,2,3,4,5,6,7,8,9,10,\"11\",\"a\",\"b\",\"c\"]",
        "[1,2,3,4,5,6,7,8,9,10,1e100,\"a\",\"b\",\"c\"]",
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\",null]",
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\","
        "\"12345678901234567890123456789012\"]"
    })
    {
        const TemperaturePageValues previous = values;
        check(parseTemperaturePageValues(invalid, values) != nullptr,
              "invalid snapshot supplies an explicit error");
        check(values.numeric == previous.numeric && values.daily == previous.daily,
              "invalid snapshot never partially replaces values");
    }
    const char *wrongDailyType =
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\",12]";
    const TemperaturePageValues previous = values;
    check(parseTemperaturePageValues(wrongDailyType, values) != nullptr &&
          values.numeric == previous.numeric && values.daily == previous.daily,
          "daily entries must be strings and rejection is atomic");
    check(!parseTemperaturePageValues(
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\",\"c\"]", values) &&
          values.numeric[10] == 11 && strcmp(values.daily[2].data(), "c") == 0,
          "valid full snapshot recovers after invalid updates");
    std::printf("PASS: %zu temperature-page checks\n", checks);
    return 0;
}
