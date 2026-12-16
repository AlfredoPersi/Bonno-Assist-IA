#include "bono_habits.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace {
std::string CleanName(const std::string& name) {
    std::string clean = name.substr(0, HabitTracker::kMaxNameLength);
    std::replace_if(clean.begin(), clean.end(), [](char c) { return c == '\t' || c == '\n' || c == '\r'; }, ' ');
    return clean;
}

bool SameName(const std::string& a, const std::string& b) {
    return a.size() == b.size() &&
           std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
               return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
           });
}
}  // namespace

bool HabitTracker::Create(const std::string& name, int daily_target) {
    const std::string clean = CleanName(name);
    if (clean.empty() || daily_target < 1 || habits_.size() >= kMaxHabits) {
        return false;
    }
    const bool exists = std::any_of(habits_.begin(), habits_.end(), [&](const Habit& h) { return SameName(h.name, clean); });
    if (exists) {
        return false;
    }
    habits_.push_back({clean, daily_target, 0, 0, -1, 0});
    return true;
}

bool HabitTracker::Remove(const std::string& name) {
    const auto found = std::find_if(habits_.begin(), habits_.end(), [&](const Habit& h) { return SameName(h.name, name); });
    if (found == habits_.end()) {
        return false;
    }
    habits_.erase(found);
    return true;
}

HabitProgress HabitTracker::ToProgress(const Habit& habit, int64_t day) {
    const int count = habit.count_day == day ? habit.count_today : 0;
    const bool streak_alive = habit.last_completed_day >= day - 1;
    return {habit.name, count, habit.daily_target, streak_alive ? habit.streak_days : 0,
            count >= habit.daily_target, false};
}

std::optional<HabitProgress> HabitTracker::CheckIn(const std::string& name, int amount, int64_t day) {
    const auto found = std::find_if(habits_.begin(), habits_.end(), [&](const Habit& h) { return SameName(h.name, name); });
    if (found == habits_.end() || amount < 1) {
        return std::nullopt;
    }
    if (found->count_day != day) {
        found->count_day = day;
        found->count_today = 0;
    }
    const bool was_complete = found->count_today >= found->daily_target;
    found->count_today += amount;
    const bool completes_now = !was_complete && found->count_today >= found->daily_target;
    if (completes_now) {
        found->streak_days = found->last_completed_day == day - 1 ? found->streak_days + 1 : 1;
        found->last_completed_day = day;
    }
    HabitProgress progress = ToProgress(*found, day);
    progress.completed_by_this_check_in = completes_now;
    return progress;
}

std::vector<HabitProgress> HabitTracker::ProgressOn(int64_t day) const {
    std::vector<HabitProgress> all;
    for (const auto& habit : habits_) {
        all.push_back(ToProgress(habit, day));
    }
    return all;
}

std::string HabitTracker::SummaryOn(int64_t day) const {
    if (habits_.empty()) {
        return "No hay habitos creados.";
    }
    std::string text;
    for (const auto& progress : ProgressOn(day)) {
        text += progress.name + ": " + std::to_string(progress.count_today) + "/" + std::to_string(progress.daily_target) +
                " hoy, racha " + std::to_string(progress.streak_days) + (progress.streak_days == 1 ? " dia" : " dias") + "\n";
    }
    return text;
}

std::string HabitTracker::Serialize() const {
    std::string text;
    for (const auto& h : habits_) {
        text += h.name + '\t' + std::to_string(h.daily_target) + '\t' + std::to_string(h.count_day) + '\t' +
                std::to_string(h.count_today) + '\t' + std::to_string(h.last_completed_day) + '\t' +
                std::to_string(h.streak_days) + '\n';
    }
    return text;
}

void HabitTracker::Load(const std::string& serialized) {
    habits_.clear();
    std::istringstream lines(serialized);
    std::string line;
    while (std::getline(lines, line) && habits_.size() < kMaxHabits) {
        std::vector<std::string> fields;
        std::istringstream parts(line);
        std::string field;
        while (std::getline(parts, field, '\t')) {
            fields.push_back(field);
        }
        if (fields.size() != 6 || fields[0].empty()) {
            continue;
        }
        const int target = std::atoi(fields[1].c_str());
        if (target < 1) {
            continue;
        }
        habits_.push_back({CleanName(fields[0]), target, std::atoll(fields[2].c_str()), std::atoi(fields[3].c_str()),
                           std::atoll(fields[4].c_str()), std::atoi(fields[5].c_str())});
    }
}
