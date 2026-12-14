#include "../conversation_end_phrase.h"

#include <cstdio>

static int failures = 0;

static void Expect(const char* utterance, bool expected) {
    if (IsConversationEndPhrase(utterance) != expected) {
        std::printf("FAIL: \"%s\" expected %d\n", utterance, expected);
        ++failures;
    }
}

int main() {
    Expect("Gracias.", true);
    Expect("  ¡Gracias!  ", true);
    Expect("LISTO", true);
    Expect("Eso es todo.", true);
    Expect("eso   es  todo", true);
    Expect("Listo, ahora subí el brillo", false);
    Expect("gracias por todo", false);
    Expect("", false);
    Expect("todo", false);
    std::printf(failures == 0 ? "OK\n" : "FAILED\n");
    return failures;
}
