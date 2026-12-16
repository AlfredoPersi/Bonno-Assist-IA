#pragma once

#include <string>

enum class WeatherKind { kSunny, kPartlyCloudy, kCloudy, kFog, kRain, kStorm, kSnow };

struct WeatherReading {
    std::string place;
    int temperature_c;
    int feels_like_c;
    int max_c;
    int min_c;
    int humidity_percent;
    int wind_kmh;
    int rain_probability_percent;
    int weather_code;
    WeatherKind kind;
};

struct GeoPlace {
    std::string name;
    double latitude;
    double longitude;
};

std::string UrlEncode(const std::string& text);
std::string BuildGeocodingUrl(const std::string& city);
std::string BuildForecastUrl(double latitude, double longitude);
const char* DescribeWeatherCode(int code);
bool ParseGeocoding(const std::string& json, GeoPlace& place);
WeatherKind WeatherKindFromCode(int code);
bool ParseForecast(const std::string& json, const std::string& place_name, WeatherReading& reading);
std::string DescribeReading(const WeatherReading& reading);
bool FormatForecast(const std::string& json, const std::string& place_name, std::string& summary);
