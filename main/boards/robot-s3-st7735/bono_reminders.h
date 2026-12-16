#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct Reminder {
    int id;
    int64_t due_epoch;
    bool is_timer;
    std::string label;
};

class ReminderScheduler {
public:
    static constexpr size_t kMaxReminders = 10;
    static constexpr size_t kMaxLabelLength = 60;

    int Add(int64_t due_epoch, const std::string& label, bool is_timer);
    bool Cancel(int id);
    std::vector<Reminder> TakeDue(int64_t now_epoch);
    const std::vector<Reminder>& Items() const { return items_; }
    std::string Serialize() const;
    void Load(const std::string& serialized);

private:
    std::vector<Reminder> items_;
    int next_id_ = 1;
};
