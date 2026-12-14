#include "conversation_end_phrase.h"

#include <cctype>
#include <cstddef>

namespace {

const char* const kEndPhrases[] = {"eso es todo", "gracias", "listo"};

bool IsIgnorableByte(unsigned char byte) {
    return byte >= 0x80 || (!std::isalnum(byte) && byte != ' ');
}

std::string NormalizeUtterance(const std::string& utterance) {
    std::string normalized;
    bool previous_was_space = true;
    for (unsigned char byte : utterance) {
        if (IsIgnorableByte(byte)) {
            continue;
        }
        if (byte == ' ') {
            if (!previous_was_space) {
                normalized.push_back(' ');
            }
            previous_was_space = true;
            continue;
        }
        normalized.push_back(static_cast<char>(std::tolower(byte)));
        previous_was_space = false;
    }
    if (!normalized.empty() && normalized.back() == ' ') {
        normalized.pop_back();
    }
    return normalized;
}

}  // namespace

bool IsConversationEndPhrase(const std::string& utterance) {
    const std::string normalized = NormalizeUtterance(utterance);
    for (const char* phrase : kEndPhrases) {
        if (normalized == phrase) {
            return true;
        }
    }
    return false;
}
