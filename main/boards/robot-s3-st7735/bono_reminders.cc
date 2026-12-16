#include "bono_reminders.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace {
std::string SanitizeLabel(const std::string& label) {
    std::string clean = label.substr(0, ReminderScheduler::kMaxLabelLength);
    std::replace_if(clean.begin(), clean.end(), [](char c) { return c == '\t' || c == '\n' || c == '\r'; }, ' ');
    return clean;
}
}  // namespace

int ReminderScheduler::Add(int64_t due_epoch, const std::string& label, bool is_timer) {
    if (items_.size() >= kMaxReminders) {
        return 0;
    }
    const int id = next_id_++;
    items_.push_back({id, due_epoch, is_timer, SanitizeLabel(label)});
    return id;
}

bool ReminderScheduler::Cancel(int id) {
    const auto found = std::find_if(items_.begin(), items_.end(), [id](const Reminder& item) { return item.id == id; });
    if (found == items_.end()) {
        return false;
    }
    items_.erase(found);
    return true;
}

std::vector<Reminder> ReminderScheduler::TakeDue(int64_t now_epoch) {
    std::vector<Reminder> due;
    const auto first_pending = std::stable_partition(
        items_.begin(), items_.end(), [now_epoch](const Reminder& item) { return item.due_epoch <= now_epoch; });
    due.assign(items_.begin(), first_pending);
    items_.erase(items_.begin(), first_pending);
    std::sort(due.begin(), due.end(), [](const Reminder& a, const Reminder& b) { return a.due_epoch < b.due_epoch; });
    return due;
}

std::string ReminderScheduler::Serialize() const {
    std::string text;
    for (const auto& item : items_) {
        text += std::to_string(item.id) + '\t' + std::to_string(item.due_epoch) + '\t' + (item.is_timer ? '1' : '0') +
                '\t' + item.label + '\n';
    }
    return text;
}

void ReminderScheduler::Load(const std::string& serialized) {
    items_.clear();
    next_id_ = 1;
    std::istringstream lines(serialized);
    std::string line;
    while (std::getline(lines, line) && items_.size() < kMaxReminders) {
        const size_t first = line.find('\t');
        const size_t second = first == std::string::npos ? first : line.find('\t', first + 1);
        const size_t third = second == std::string::npos ? second : line.find('\t', second + 1);
        if (third == std::string::npos) {
            continue;
        }
        const int id = std::atoi(line.substr(0, first).c_str());
        if (id <= 0) {
            continue;
        }
        const int64_t due = std::atoll(line.substr(first + 1, second - first - 1).c_str());
        const bool is_timer = line[second + 1] == '1';
        items_.push_back({id, due, is_timer, SanitizeLabel(line.substr(third + 1))});
        next_id_ = std::max(next_id_, id + 1);
    }
}
