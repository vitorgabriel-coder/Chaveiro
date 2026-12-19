#include "store.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    assert(store_set("a", "Vitor"));
    assert(store_ttl("a", 100) == -1);
    assert(store_expire("a", 2, 100));
    assert(store_ttl("a", 1100) == 1);
    assert(store_get("a", 2099));
    assert(!store_get("a", 2100));
    assert(store_ttl("a", 2100) == -2);
    // Mais chaves que posições garantem colisões.
    char key[32];
    for (int i = 0; i < 5000; i++) {
        sprintf(key, "chave:%d", i);
        assert(store_set(key, key));
        if (i % 2) assert(store_expire(key, 1, 0));
    }
    store_sweep(1000);
    for (int i = 0; i < 5000; i++) {
        sprintf(key, "chave:%d", i);
        const char *value = store_get(key, 1000);
        if (i % 2) assert(!value);
        else assert(value && !strcmp(key, value));
    }
    store_clear();
    puts("Tabela hash e expiração OK");
}
