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
        "[71.775,70.75,68.4,63.349999999999994,78.1,75.5,"
        "65,64,63,61,59,"
        "\"45\",\"67\",\"38\",\"55\","
        "\"42\",\"64\",\"35\",\"53\","
        "\"44\",\"66\",\"37\",\"54\"]", values),
        "parse supplied temperature and forecast feed");
    check(values.numeric[0] == 71.775f && values.numeric[5] == 75.5f &&
          values.numeric[6] == 65 && values.numeric[10] == 59,
          "preserve current and hourly positions and numeric precision");
    check(strcmp(values.daily[0].data(), "45") == 0 &&
          strcmp(values.daily[11].data(), "54") == 0,
          "preserve daily daytime and overnight min/max strings");
    check(!parseTemperaturePageValues(
        " [ -10, 0, 1, 2.5, 3e1, 32, 1, 2, 3, 4, 5,"
        "\"a\",\"b\",\"c\",\"d\",\"e\",\"f\","
        "\"g\",\"h\",\"i\",\"j\",\"k\",\"l\" ] ", values) &&
          values.numeric[0] == -10 && values.numeric[4] == 30,
          "accept whitespace, integers, negative values, zero, and exponent notation");

    for (const char *invalid : {
        "", "not JSON", "[1,2,3", "[]", "[1,2,3,4,5]", "[1,2,3,4,5,6,7]",
        "{\"0\":1}", "\"[1,2,3,4,5,6]\"", "[1,2,3,4,5,null]",
        "[1,2,3,4,5,\"6\"]", "[1,2,3,4,5,true]", "[1,2,3,4,5,{}]",
        "[1,2,3,4,5,[]]", "[1,2,3,4,5,1e100]", "[1,2,3,4,5,NaN]",
        "[1,2,3,4,5,Infinity]"
    })
    {
        const TemperaturePageValues previous = values;
        check(parseTemperaturePageValues(invalid, values) != nullptr,
              "invalid snapshot supplies an explicit error");
        check(values.numeric == previous.numeric && values.daily == previous.daily,
              "invalid snapshot never partially replaces values");
    }
    const char *wrongDailyType =
        "[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23]";
    const TemperaturePageValues previous = values;
    check(parseTemperaturePageValues(wrongDailyType, values) != nullptr &&
          values.numeric == previous.numeric && values.daily == previous.daily,
          "daily entries must be strings and rejection is atomic");
    check(!parseTemperaturePageValues(
        "[1,2,3,4,5,6,7,8,9,10,11,\"a\",\"b\",\"c\",\"d\","
        "\"e\",\"f\",\"g\",\"h\",\"i\",\"j\",\"k\",\"l\"]", values) &&
          values.numeric[10] == 11 && strcmp(values.daily[11].data(), "l") == 0,
          "valid full snapshot recovers after invalid updates");
    std::printf("PASS: %zu temperature-page checks\n", checks);
    return 0;
}
