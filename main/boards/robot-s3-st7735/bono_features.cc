#include "bono_features.h"

#include "application.h"
#include "assets/lang_config.h"
#include "board.h"
#include "eyes_display.h"
#include "bono_clock.h"
#include "bono_habits.h"
#include "bono_reminders.h"
#include "bono_weather.h"
#include "bono_wiz_light.h"
#include "mcp_server.h"
#include "settings.h"

#include <arpa/inet.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <ctime>
#include <expected>
#include <mutex>

#define TAG "BonoFeatures"

namespace {
constexpr const char* kSettingsNamespace = "bono_feat";
constexpr const char* kDefaultPlaceName = "La Plata";
constexpr double kDefaultLatitude = -34.9215;
constexpr double kDefaultLongitude = -57.9545;
constexpr int kAlertSeconds = 15;
constexpr size_t kMaxHttpBodyBytes = 8192;
constexpr int kHttpTimeoutMs = 8000;
constexpr int kHttpConnectionId = 3;

using TextResult = std::expected<std::string, std::string>;

class BonoFeatures {
public:
    void Start(EyesDisplay* eyes) {
        eyes_ = eyes;
        LoadState();
        RegisterTools();
        const esp_timer_create_args_t timer_args = {
            .callback = &BonoFeatures::OnTimerTick,
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "bono_features",
            .skip_unhandled_events = true,
        };
        esp_timer_handle_t timer = nullptr;
        ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
        ESP_ERROR_CHECK(esp_timer_start_periodic(timer, 1000000));
    }

private:
    std::mutex mutex_;
    ReminderScheduler reminders_;
    HabitTracker habits_;
    EyesDisplay* eyes_ = nullptr;
    int64_t alert_dismiss_epoch_ = 0;

    static bool ClockIsSet() { return time(nullptr) >= kMinValidEpoch; }
    static int64_t NowEpoch() { return static_cast<int64_t>(time(nullptr)); }

    void LoadState() {
        Settings settings(kSettingsNamespace);
        reminders_.Load(settings.GetString("rem"));
        habits_.Load(settings.GetString("hab"));
    }

    void SaveReminders() {
        Settings settings(kSettingsNamespace, true);
        settings.SetString("rem", reminders_.Serialize());
    }

    void SaveHabits() {
        Settings settings(kSettingsNamespace, true);
        settings.SetString("hab", habits_.Serialize());
    }

    static void OnTimerTick(void* arg) { static_cast<BonoFeatures*>(arg)->CheckDueReminders(); }

    void CheckDueReminders() {
        if (!ClockIsSet()) {
            return;
        }
        std::vector<Reminder> due;
        bool dismiss_alert = false;
        {
            std::lock_guard lock(mutex_);
            const int64_t now = NowEpoch();
            due = reminders_.TakeDue(now);
            if (alert_dismiss_epoch_ != 0 && now >= alert_dismiss_epoch_ && due.empty()) {
                alert_dismiss_epoch_ = 0;
                dismiss_alert = true;
            }
        }
        if (due.empty() && !dismiss_alert) {
            return;
        }
        Application::GetInstance().Schedule([this, due = std::move(due), dismiss_alert]() {
            if (dismiss_alert) {
                Application::GetInstance().DismissAlert();
                return;
            }
            {
                std::lock_guard lock(mutex_);
                SaveReminders();
                alert_dismiss_epoch_ = NowEpoch() + kAlertSeconds;
            }
            for (const auto& reminder : due) {
                Application::GetInstance().Alert(reminder.is_timer ? "Temporizador" : "Recordatorio",
                                                 reminder.label.c_str(), "happy", Lang::Sounds::OGG_EXCLAMATION);
            }
        });
    }

    static std::string DescribeDue(const Reminder& reminder, int64_t now) {
        const int64_t minutes = std::max<int64_t>(0, (reminder.due_epoch - now + 59) / 60);
        return "id " + std::to_string(reminder.id) + ": " + reminder.label + " (en " + std::to_string(minutes) +
               " min, " + FormatSpanishDateTime(reminder.due_epoch) + ")";
    }

    ToolResult AddReminder(int64_t due_epoch, const std::string& label, bool is_timer) {
        std::lock_guard lock(mutex_);
        const int id = reminders_.Add(due_epoch, label, is_timer);
        if (id == 0) {
            return std::unexpected("Hay demasiados recordatorios activos, cancela alguno primero");
        }
        SaveReminders();
        return std::string("Listo, id ") + std::to_string(id) + " para " + FormatSpanishDateTime(due_epoch);
    }

    ToolResult HandleGetTime() {
        if (!ClockIsSet()) {
            return std::unexpected("El reloj todavia no esta sincronizado");
        }
        const int64_t now = NowEpoch();
        const time_t seconds = static_cast<time_t>(now);
        struct tm parts {};
        gmtime_r(&seconds, &parts);
        if (eyes_ != nullptr) {
            eyes_->ShowClock(parts.tm_hour, parts.tm_min);
        }
        return FormatSpanishDateTime(now);
    }

    ToolResult HandleStartTimer(const PropertyList& properties) {
        if (!ClockIsSet()) {
            return std::unexpected("El reloj todavia no esta sincronizado");
        }
        const int seconds = properties["seconds"].value<int>();
        return AddReminder(NowEpoch() + seconds, properties["label"].value<std::string>(), true);
    }

    ToolResult HandleAddReminder(const PropertyList& properties) {
        if (!ClockIsSet()) {
            return std::unexpected("El reloj todavia no esta sincronizado");
        }
        const std::string at_time = properties["at_time"].value<std::string>();
        const int in_minutes = properties["in_minutes"].value<int>();
        const int64_t now = NowEpoch();
        int64_t due_epoch = 0;
        if (!at_time.empty()) {
            int hour = 0;
            int minute = 0;
            if (!ParseClockTime(at_time, hour, minute)) {
                return std::unexpected("at_time debe tener formato HH:MM de 24 horas");
            }
            due_epoch = NextClockOccurrence(now, hour, minute);
        } else if (in_minutes > 0) {
            due_epoch = now + static_cast<int64_t>(in_minutes) * 60;
        } else {
            return std::unexpected("Indica in_minutes o at_time");
        }
        return AddReminder(due_epoch, properties["message"].value<std::string>(), false);
    }

    ToolResult HandleListReminders() {
        std::lock_guard lock(mutex_);
        if (reminders_.Items().empty()) {
            return std::string("No hay recordatorios ni temporizadores activos.");
        }
        const int64_t now = NowEpoch();
        std::string text;
        for (const auto& reminder : reminders_.Items()) {
            text += DescribeDue(reminder, now) + "\n";
        }
        return text;
    }

    ToolResult HandleCancelReminder(const PropertyList& properties) {
        std::lock_guard lock(mutex_);
        if (!reminders_.Cancel(properties["id"].value<int>())) {
            return std::unexpected("No existe un recordatorio con ese id");
        }
        SaveReminders();
        return true;
    }

    static TextResult HttpGetText(const std::string& url) {
        auto network = Board::GetInstance().GetNetwork();
        auto http = network ? network->CreateHttp(kHttpConnectionId) : nullptr;
        if (!http) {
            return std::unexpected("Sin conexion de red");
        }
        http->SetTimeout(kHttpTimeoutMs);
        if (auto opened = http->Open("GET", url); !opened) {
            return std::unexpected("No pude conectar: " + opened.error().ToString());
        }
        auto status = http->GetStatusCode();
        if (!status || *status != 200) {
            http->Close();
            return std::unexpected("El servicio respondio con error");
        }
        std::string body;
        char buffer[512];
        while (body.size() < kMaxHttpBodyBytes) {
            auto received = http->Read(buffer, sizeof(buffer));
            if (!received) {
                http->Close();
                return std::unexpected("Se corto la descarga");
            }
            if (*received <= 0) {
                break;
            }
            body.append(buffer, static_cast<size_t>(*received));
        }
        http->Close();
        return body;
    }

    static std::expected<GeoPlace, std::string> Geocode(const std::string& city) {
        auto body = HttpGetText(BuildGeocodingUrl(city));
        if (!body) {
            return std::unexpected(body.error());
        }
        GeoPlace place{};
        if (!ParseGeocoding(*body, place)) {
            return std::unexpected("No encontre la ciudad " + city);
        }
        return place;
    }

    static void SaveDefaultPlace(const GeoPlace& place) {
        char latitude[24];
        char longitude[24];
        std::snprintf(latitude, sizeof(latitude), "%.4f", place.latitude);
        std::snprintf(longitude, sizeof(longitude), "%.4f", place.longitude);
        Settings settings(kSettingsNamespace, true);
        settings.SetString("dcity", place.name);
        settings.SetString("dlat", latitude);
        settings.SetString("dlon", longitude);
    }

    static std::expected<GeoPlace, std::string> ResolvePlace(const std::string& requested_city) {
        if (!requested_city.empty()) {
            return Geocode(requested_city);
        }
        Settings settings(kSettingsNamespace);
        const std::string saved_latitude = settings.GetString("dlat");
        if (saved_latitude.empty()) {
            return GeoPlace{kDefaultPlaceName, kDefaultLatitude, kDefaultLongitude};
        }
        return GeoPlace{settings.GetString("dcity"), std::atof(saved_latitude.c_str()),
                        std::atof(settings.GetString("dlon").c_str())};
    }

    ToolResult HandleGetWeather(const PropertyList& properties) {
        auto place = ResolvePlace(properties["city"].value<std::string>());
        if (!place) {
            return std::unexpected(place.error());
        }
        auto body = HttpGetText(BuildForecastUrl(place->latitude, place->longitude));
        if (!body) {
            return std::unexpected(body.error());
        }
        WeatherReading reading{};
        if (!ParseForecast(*body, place->name, reading)) {
            return std::unexpected("No pude interpretar el pronostico");
        }
        if (eyes_ != nullptr) {
            eyes_->ShowWeather(reading);
        }
        return DescribeReading(reading);
    }

    ToolResult HandleSetDefaultCity(const PropertyList& properties) {
        auto place = Geocode(properties["city"].value<std::string>());
        if (!place) {
            return std::unexpected(place.error());
        }
        SaveDefaultPlace(*place);
        return "Ciudad por defecto: " + place->name;
    }

    ToolResult HandleCreateHabit(const PropertyList& properties) {
        std::lock_guard lock(mutex_);
        if (!habits_.Create(properties["name"].value<std::string>(), properties["daily_target"].value<int>())) {
            return std::unexpected("No pude crear el habito: nombre repetido, vacio o limite alcanzado");
        }
        SaveHabits();
        return true;
    }

    ToolResult HandleCheckInHabit(const PropertyList& properties) {
        if (!ClockIsSet()) {
            return std::unexpected("El reloj todavia no esta sincronizado");
        }
        std::lock_guard lock(mutex_);
        auto progress = habits_.CheckIn(properties["name"].value<std::string>(), properties["amount"].value<int>(),
                                        NowEpoch() / kSecondsPerDay);
        if (!progress) {
            return std::unexpected("No existe ese habito");
        }
        SaveHabits();
        std::string text = progress->name + ": " + std::to_string(progress->count_today) + "/" +
                           std::to_string(progress->daily_target) + " hoy, racha " +
                           std::to_string(progress->streak_days) + " dias";
        if (progress->completed_by_this_check_in) {
            text += ". Objetivo del dia cumplido";
        }
        return text;
    }

    ToolResult HandleHabitStatus() {
        if (!ClockIsSet()) {
            return std::unexpected("El reloj todavia no esta sincronizado");
        }
        std::lock_guard lock(mutex_);
        return habits_.SummaryOn(NowEpoch() / kSecondsPerDay);
    }

    ToolResult HandleDeleteHabit(const PropertyList& properties) {
        std::lock_guard lock(mutex_);
        if (!habits_.Remove(properties["name"].value<std::string>())) {
            return std::unexpected("No existe ese habito");
        }
        SaveHabits();
        return true;
    }

    static ToolResult HandleSetLight(const PropertyList& properties) {
        const std::string message =
            BuildWizPilotMessage(properties["on"].value<bool>(), properties["brightness"].value<int>());
        const int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (sock < 0) {
            return std::unexpected("No pude abrir el socket");
        }
        const int enabled = 1;
        setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &enabled, sizeof(enabled));
        sockaddr_in target{};
        target.sin_family = AF_INET;
        target.sin_port = htons(kWizUdpPort);
        target.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        bool sent = false;
        for (int attempt = 0; attempt < 2; ++attempt) {
            sent |= sendto(sock, message.data(), message.size(), 0, reinterpret_cast<sockaddr*>(&target),
                           sizeof(target)) > 0;
        }
        close(sock);
        if (!sent) {
            return std::unexpected("No pude enviar el comando a la red");
        }
        return std::string("Comando enviado a las luces WiZ de la red (sin confirmacion)");
    }

    void RegisterTools() {
        auto& server = McpServer::GetInstance();
        server.AddTool("self.clock.get_time",
                       "Get the current local date and time (day of week, date and HH:MM) and show a digital clock on the screen.", PropertyList(),
                       [this](const PropertyList&) { return HandleGetTime(); });
        server.AddTool("self.timer.start",
                       "Start a countdown timer. When it ends the device shows an alert with the label.",
                       PropertyList({Property("seconds", kPropertyTypeInteger, 1, 86400),
                                     Property("label", kPropertyTypeString, std::string("Temporizador"))}),
                       [this](const PropertyList& p) { return HandleStartTimer(p); });
        server.AddTool("self.reminder.add",
                       "Create a reminder that shows an alert with the message. Use in_minutes for relative "
                       "times, or at_time (HH:MM, 24 hours) for the next time that clock time occurs.",
                       PropertyList({Property("message", kPropertyTypeString),
                                     Property("in_minutes", kPropertyTypeInteger, 0, 0, 10080),
                                     Property("at_time", kPropertyTypeString, std::string(""))}),
                       [this](const PropertyList& p) { return HandleAddReminder(p); });
        server.AddTool("self.reminder.list", "List active reminders and timers with their ids.", PropertyList(),
                       [this](const PropertyList&) { return HandleListReminders(); });
        server.AddTool("self.reminder.cancel", "Cancel a reminder or timer by id.",
                       PropertyList({Property("id", kPropertyTypeInteger, 1, 1000000)}),
                       [this](const PropertyList& p) { return HandleCancelReminder(p); });
        server.AddTool("self.weather.get",
                       "Get the current weather and today's forecast and show it on the screen. Leave city empty to use the saved city (La Plata by default).",
                       PropertyList({Property("city", kPropertyTypeString, std::string(""))}),
                       [this](const PropertyList& p) { return HandleGetWeather(p); });
        server.AddTool("self.weather.set_default_city", "Save the city used by default for weather questions.",
                       PropertyList({Property("city", kPropertyTypeString)}),
                       [this](const PropertyList& p) { return HandleSetDefaultCity(p); });
        server.AddTool("self.habit.create",
                       "Create a daily habit to track, with how many times per day it should be done "
                       "(for example water: 8).",
                       PropertyList({Property("name", kPropertyTypeString),
                                     Property("daily_target", kPropertyTypeInteger, 1, 1, 50)}),
                       [this](const PropertyList& p) { return HandleCreateHabit(p); });
        server.AddTool("self.habit.check_in", "Record progress on a habit today, for example one glass of water.",
                       PropertyList({Property("name", kPropertyTypeString),
                                     Property("amount", kPropertyTypeInteger, 1, 1, 50)}),
                       [this](const PropertyList& p) { return HandleCheckInHabit(p); });
        server.AddTool("self.habit.status", "Show today's progress and streak of every habit.", PropertyList(),
                       [this](const PropertyList&) { return HandleHabitStatus(); });
        server.AddTool("self.habit.delete", "Delete a habit.", PropertyList({Property("name", kPropertyTypeString)}),
                       [this](const PropertyList& p) { return HandleDeleteHabit(p); });
        server.AddTool("self.light.set",
                       "Turn WiZ smart lights on the local network on or off and set brightness (10-100).",
                       PropertyList({Property("on", kPropertyTypeBoolean),
                                     Property("brightness", kPropertyTypeInteger, 100, 1, 100)}),
                       [](const PropertyList& p) { return HandleSetLight(p); });
    }
};
}  // namespace

void RegisterBonoFeatures(EyesDisplay* eyes) {
    static BonoFeatures features;
    features.Start(eyes);
    ESP_LOGI(TAG, "Clock, reminders, weather, habits and light tools registered");
}
