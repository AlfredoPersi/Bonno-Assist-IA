#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct HabitProgress {
    std::string name;
    int count_today;
    int daily_target;
    int streak_days;
    bool completed_today;
    bool completed_by_this_check_in;
};

class HabitTracker {
public:
    static constexpr size_t kMaxHabits = 8;
    static constexpr size_t kMaxNameLength = 30;

    bool Create(const std::string& name, int daily_target);
    bool Remove(const std::string& name);
    std::optional<HabitProgress> CheckIn(const std::string& name, int amount, int64_t day);
    std::vector<HabitProgress> ProgressOn(int64_t day) const;
    std::string SummaryOn(int64_t day) const;
    std::string Serialize() const;
    void Load(const std::string& serialized);

private:
    struct Habit {
        std::string name;
        int daily_target;
        int64_t count_day;
        int count_today;
        int64_t last_completed_day;
        int streak_days;
    };

    static HabitProgress ToProgress(const Habit& habit, int64_t day);
    std::vector<Habit> habits_;
};
