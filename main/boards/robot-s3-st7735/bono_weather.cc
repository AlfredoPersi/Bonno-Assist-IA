#include "bono_weather.h"

#include <cJSON.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>

namespace {
using JsonPtr = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

bool ReadNumber(const cJSON* object, const char* key, double& value) {
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
    if (!cJSON_IsNumber(item)) {
        return false;
    }
    value = item->valuedouble;
    return true;
}

bool ReadFirstOfArray(const cJSON* object, const char* key, double& value) {
    const cJSON* array = cJSON_GetObjectItemCaseSensitive(object, key);
    const cJSON* first = cJSON_IsArray(array) ? cJSON_GetArrayItem(array, 0) : nullptr;
    if (!cJSON_IsNumber(first)) {
        return false;
    }
    value = first->valuedouble;
    return true;
}
}  // namespace

std::string UrlEncode(const std::string& text) {
    std::string encoded;
    char buffer[4];
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += static_cast<char>(c);
        } else {
            std::snprintf(buffer, sizeof(buffer), "%%%02X", c);
            encoded += buffer;
        }
    }
    return encoded;
}

std::string BuildGeocodingUrl(const std::string& city) {
    return "https://geocoding-api.open-meteo.com/v1/search?count=1&language=es&format=json&name=" + UrlEncode(city);
}

std::string BuildForecastUrl(double latitude, double longitude) {
    char coordinates[64];
    std::snprintf(coordinates, sizeof(coordinates), "latitude=%.4f&longitude=%.4f", latitude, longitude);
    return std::string("https://api.open-meteo.com/v1/forecast?") + coordinates +
           "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m"
           "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=1";
}

const char* DescribeWeatherCode(int code) {
    if (code == 0) return "despejado";
    if (code == 1) return "mayormente despejado";
    if (code == 2) return "parcialmente nublado";
    if (code == 3) return "nublado";
    if (code == 45 || code == 48) return "niebla";
    if (code >= 51 && code <= 57) return "llovizna";
    if (code >= 61 && code <= 67) return "lluvia";
    if (code >= 71 && code <= 77) return "nieve";
    if (code >= 80 && code <= 82) return "chubascos";
    if (code == 85 || code == 86) return "nevadas";
    if (code >= 95 && code <= 99) return "tormenta";
    return "condicion desconocida";
}

bool ParseGeocoding(const std::string& json, GeoPlace& place) {
    JsonPtr root(cJSON_Parse(json.c_str()), cJSON_Delete);
    const cJSON* results = root ? cJSON_GetObjectItemCaseSensitive(root.get(), "results") : nullptr;
    const cJSON* first = cJSON_IsArray(results) ? cJSON_GetArrayItem(results, 0) : nullptr;
    const cJSON* name = first ? cJSON_GetObjectItemCaseSensitive(first, "name") : nullptr;
    double latitude = 0;
    double longitude = 0;
    if (!cJSON_IsString(name) || !ReadNumber(first, "latitude", latitude) || !ReadNumber(first, "longitude", longitude)) {
        return false;
    }
    place = {name->valuestring, latitude, longitude};
    return true;
}

WeatherKind WeatherKindFromCode(int code) {
    if (code == 0 || code == 1) return WeatherKind::kSunny;
    if (code == 2) return WeatherKind::kPartlyCloudy;
    if (code == 3) return WeatherKind::kCloudy;
    if (code == 45 || code == 48) return WeatherKind::kFog;
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return WeatherKind::kRain;
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WeatherKind::kSnow;
    if (code >= 95 && code <= 99) return WeatherKind::kStorm;
    return WeatherKind::kCloudy;
}

bool ParseForecast(const std::string& json, const std::string& place_name, WeatherReading& reading) {
    JsonPtr root(cJSON_Parse(json.c_str()), cJSON_Delete);
    const cJSON* current = root ? cJSON_GetObjectItemCaseSensitive(root.get(), "current") : nullptr;
    const cJSON* daily = root ? cJSON_GetObjectItemCaseSensitive(root.get(), "daily") : nullptr;
    double temperature = 0, feels_like = 0, humidity = 0, code = 0, wind = 0;
    double max_temperature = 0, min_temperature = 0, rain_probability = 0;
    const bool has_current = current && ReadNumber(current, "temperature_2m", temperature) &&
                             ReadNumber(current, "apparent_temperature", feels_like) &&
                             ReadNumber(current, "relative_humidity_2m", humidity) &&
                             ReadNumber(current, "weather_code", code) && ReadNumber(current, "wind_speed_10m", wind);
    const bool has_daily = daily && ReadFirstOfArray(daily, "temperature_2m_max", max_temperature) &&
                           ReadFirstOfArray(daily, "temperature_2m_min", min_temperature) &&
                           ReadFirstOfArray(daily, "precipitation_probability_max", rain_probability);
    if (!has_current || !has_daily) {
        return false;
    }
    const int weather_code = static_cast<int>(code);
    reading = {place_name,
               static_cast<int>(std::lround(temperature)),
               static_cast<int>(std::lround(feels_like)),
               static_cast<int>(std::lround(max_temperature)),
               static_cast<int>(std::lround(min_temperature)),
               static_cast<int>(std::lround(humidity)),
               static_cast<int>(std::lround(wind)),
               static_cast<int>(std::lround(rain_probability)),
               weather_code,
               WeatherKindFromCode(weather_code)};
    return true;
}

std::string DescribeReading(const WeatherReading& reading) {
    char text[256];
    std::snprintf(text, sizeof(text),
                  "%s: %d grados (sensacion %d), %s, humedad %d%%, viento %d km/h. "
                  "Hoy: minima %d, maxima %d, probabilidad de lluvia %d%%.",
                  reading.place.c_str(), reading.temperature_c, reading.feels_like_c,
                  DescribeWeatherCode(reading.weather_code), reading.humidity_percent, reading.wind_kmh,
                  reading.min_c, reading.max_c, reading.rain_probability_percent);
    return text;
}

bool FormatForecast(const std::string& json, const std::string& place_name, std::string& summary) {
    WeatherReading reading{};
    if (!ParseForecast(json, place_name, reading)) {
        return false;
    }
    summary = DescribeReading(reading);
    return true;
}
