#include <string.h>
#include <ctype.h>
#include "trie_engine.h"

static const char *k_vocab[] = {
    "BRAIN", "BEYBRAIN", "HELLO", "HELP", "YES", "NO", "WATER", "PAIN", "THANKS", "DUMB", "FOOD", "PARK"
};

void trie_init(void) {}

float trie_get_char_priot(const char *prefix, char candidate) {
    size_t prefix_length = strlen(prefix);
    char candidate1 = (char)toupper((unsigned char) candidate);
    int matches = 0;

    for (size_t word_index = 0; word_index < sizeof(k_vocab) / sizeof(k_vocab[0]); word_index++) {
        if (strlen(k_vocab[word_index]) > prefix_length && strncasecmp(k_vocab[word_index], prefix, prefix_length) == 0) {
            if (k_vocab[word_index][prefix_length] == candidate1) {
                matches++;
            }
        }
    }

    // Multiplicative Boost if candidate completes a known prefix
    return (matches > 0) ? 1.35f : 1.0f;
}