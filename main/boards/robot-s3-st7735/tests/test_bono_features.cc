#include "bono_clock.h"
#include "bono_habits.h"
#include "bono_reminders.h"
#include "bono_weather.h"
#include "bono_wiz_light.h"

#include <cstdio>
#include <cstdlib>
#include <string>

static int failures = 0;

#define CHECK(condition)                                                    \
    do {                                                                    \
        if (!(condition)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                     \
        }                                                                   \
    } while (0)

namespace {
constexpr int64_t kMonday = 1797206400;  // 2026-12-14 00:00, a Monday

void TestClock() {
    int hour = 0, minute = 0;
    CHECK(ParseClockTime("07:05", hour, minute) && hour == 7 && minute == 5);
    CHECK(ParseClockTime("23:59", hour, minute) && hour == 23 && minute == 59);
    CHECK(!ParseClockTime("24:00", hour, minute));
    CHECK(!ParseClockTime("7", hour, minute));
    CHECK(!ParseClockTime("07:05pm", hour, minute));
    const int64_t noon = kMonday + 12 * 3600;
    CHECK(NextClockOccurrence(noon, 18, 30) == kMonday + 18 * 3600 + 30 * 60);
    CHECK(NextClockOccurrence(noon, 12, 0) == kMonday + kSecondsPerDay + 12 * 3600);
    CHECK(NextClockOccurrence(noon, 8, 0) == kMonday + kSecondsPerDay + 8 * 3600);
    CHECK(FormatSpanishDateTime(1797270300) == "lunes 14 de diciembre de 2026, 17:45");
}

void TestReminders() {
    ReminderScheduler scheduler;
    const int first = scheduler.Add(100, "agua", false);
    const int second = scheduler.Add(50, "pasta", true);
    CHECK(first == 1 && second == 2);
    CHECK(scheduler.TakeDue(49).empty());
    const auto due = scheduler.TakeDue(100);
    CHECK(due.size() == 2 && due[0].label == "pasta" && due[1].label == "agua");
    CHECK(scheduler.Items().empty());

    CHECK(scheduler.Add(10, "a", false) == 3);
    CHECK(scheduler.Cancel(3));
    CHECK(!scheduler.Cancel(3));

    for (size_t i = 0; i < ReminderScheduler::kMaxReminders; ++i) scheduler.Add(1000 + i, "x", false);
    CHECK(scheduler.Add(5, "overflow", false) == 0);

    ReminderScheduler original;
    original.Add(500, "llamar\tal medico\n", false);
    original.Add(900, "pizza", true);
    ReminderScheduler restored;
    restored.Load(original.Serialize());
    CHECK(restored.Items().size() == 2);
    CHECK(restored.Items()[0].label == "llamar al medico ");
    CHECK(restored.Items()[1].is_timer && restored.Items()[1].due_epoch == 900);
    CHECK(restored.Add(1, "nuevo", false) == 3);

    ReminderScheduler corrupt;
    corrupt.Load("garbage\n1\t2\n0\t5\t0\tbad id\n7\t8\t0\tok\n");
    CHECK(corrupt.Items().size() == 1 && corrupt.Items()[0].id == 7);
    const std::string long_label(200, 'z');
    CHECK(original.Add(1, long_label, false) != 0 && original.Items().back().label.size() == ReminderScheduler::kMaxLabelLength);
}

void TestHabits() {
    HabitTracker tracker;
    CHECK(tracker.Create("Agua", 3));
    CHECK(!tracker.Create("agua", 3));
    CHECK(!tracker.Create("", 3));
    CHECK(!tracker.Create("Cero", 0));
    CHECK(!tracker.CheckIn("nada", 1, 10).has_value());

    auto progress = tracker.CheckIn("AGUA", 2, 10);
    CHECK(progress && progress->count_today == 2 && !progress->completed_today && progress->streak_days == 0);
    progress = tracker.CheckIn("agua", 1, 10);
    CHECK(progress && progress->completed_today && progress->completed_by_this_check_in && progress->streak_days == 1);
    progress = tracker.CheckIn("agua", 1, 10);
    CHECK(progress && progress->count_today == 4 && !progress->completed_by_this_check_in && progress->streak_days == 1);

    progress = tracker.CheckIn("agua", 3, 11);
    CHECK(progress && progress->streak_days == 2 && progress->completed_by_this_check_in);
    CHECK(tracker.ProgressOn(12)[0].streak_days == 2);
    CHECK(tracker.ProgressOn(13)[0].streak_days == 0);
    CHECK(tracker.ProgressOn(13)[0].count_today == 0);
    progress = tracker.CheckIn("agua", 3, 14);
    CHECK(progress && progress->streak_days == 1);

    CHECK(tracker.SummaryOn(14) == "Agua: 3/3 hoy, racha 1 dia\n");

    HabitTracker restored;
    restored.Load(tracker.Serialize());
    CHECK(restored.SummaryOn(14) == tracker.SummaryOn(14));
    CHECK(restored.Remove("AGUA"));
    CHECK(!restored.Remove("agua"));
    CHECK(restored.SummaryOn(14) == "No hay habitos creados.");

    HabitTracker full;
    for (size_t i = 0; i < HabitTracker::kMaxHabits; ++i) CHECK(full.Create("h" + std::to_string(i), 1));
    CHECK(!full.Create("extra", 1));
}

void TestWeather() {
    CHECK(UrlEncode("San Miguel de Tucuman") == "San%20Miguel%20de%20Tucuman");
    CHECK(UrlEncode("Cordoba-1") == "Cordoba-1");
    CHECK(UrlEncode("\xC3\xB1") == "%C3%B1");
    CHECK(BuildGeocodingUrl("Salta").find("name=Salta") != std::string::npos);
    CHECK(BuildForecastUrl(-34.6, -58.4).find("latitude=-34.6000&longitude=-58.4000") != std::string::npos);
    CHECK(std::string(DescribeWeatherCode(0)) == "despejado");
    CHECK(std::string(DescribeWeatherCode(63)) == "lluvia");
    CHECK(std::string(DescribeWeatherCode(95)) == "tormenta");
    CHECK(std::string(DescribeWeatherCode(1234)) == "condicion desconocida");

    GeoPlace place{};
    CHECK(ParseGeocoding(R"({"results":[{"name":"Rosario","latitude":-32.95,"longitude":-60.64}]})", place));
    CHECK(place.name == "Rosario" && place.latitude < -32.9 && place.longitude < -60.6);
    CHECK(!ParseGeocoding(R"({"generationtime_ms":0.5})", place));
    CHECK(!ParseGeocoding("not json", place));
    CHECK(!ParseGeocoding(R"({"results":[{"name":"X"}]})", place));

    std::string summary;
    const char* forecast =
        R"({"current":{"temperature_2m":24.4,"apparent_temperature":25.6,"relative_humidity_2m":60,"weather_code":2,"wind_speed_10m":12.2},)"
        R"("daily":{"temperature_2m_max":[27.1],"temperature_2m_min":[18.4],"precipitation_probability_max":[20]}})";
    CHECK(FormatForecast(forecast, "Rosario", summary));
    CHECK(summary == "Rosario: 24 grados (sensacion 26), parcialmente nublado, humedad 60%, viento 12 km/h. "
                     "Hoy: minima 18, maxima 27, probabilidad de lluvia 20%.");
    WeatherReading reading{};
    CHECK(ParseForecast(forecast, "La Plata", reading));
    CHECK(reading.temperature_c == 24 && reading.max_c == 27 && reading.min_c == 18 && reading.humidity_percent == 60);
    CHECK(reading.kind == WeatherKind::kPartlyCloudy && reading.place == "La Plata");
    CHECK(WeatherKindFromCode(0) == WeatherKind::kSunny && WeatherKindFromCode(1) == WeatherKind::kSunny);
    CHECK(WeatherKindFromCode(3) == WeatherKind::kCloudy && WeatherKindFromCode(48) == WeatherKind::kFog);
    CHECK(WeatherKindFromCode(55) == WeatherKind::kRain && WeatherKindFromCode(81) == WeatherKind::kRain);
    CHECK(WeatherKindFromCode(73) == WeatherKind::kSnow && WeatherKindFromCode(99) == WeatherKind::kStorm);
    CHECK(WeatherKindFromCode(500) == WeatherKind::kCloudy);
    CHECK(!FormatForecast(R"({"current":{}})", "X", summary));
    CHECK(!FormatForecast("", "X", summary));
}

void TestWizLight() {
    CHECK(BuildWizPilotMessage(true, 50) == R"({"id":1,"method":"setPilot","params":{"state":true,"dimming":50}})");
    CHECK(BuildWizPilotMessage(false, 100) == R"({"id":1,"method":"setPilot","params":{"state":false,"dimming":100}})");
    CHECK(BuildWizPilotMessage(true, 1).find("\"dimming\":10") != std::string::npos);
    CHECK(BuildWizPilotMessage(true, 500).find("\"dimming\":100") != std::string::npos);
}
}  // namespace

int main() {
    TestClock();
    TestReminders();
    TestHabits();
    TestWeather();
    TestWizLight();
    if (failures == 0) {
        std::printf("all feature tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}
