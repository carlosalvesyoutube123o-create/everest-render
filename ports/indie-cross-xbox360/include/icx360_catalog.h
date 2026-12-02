#ifndef ICX360_CATALOG_H
#define ICX360_CATALOG_H

#include <stddef.h>

#define ICX360_CATALOG_MAX_SONGS 256
#define ICX360_CATALOG_NAME_MAX 48
#define ICX360_CATALOG_PATH_MAX 192

typedef struct {
    char name[ICX360_CATALOG_NAME_MAX];
    char chart[ICX360_CATALOG_PATH_MAX];
    char instrumental[ICX360_CATALOG_PATH_MAX];
    char vocals[ICX360_CATALOG_PATH_MAX];
} ICX360_CatalogEntry;

typedef struct {
    ICX360_CatalogEntry entries[ICX360_CATALOG_MAX_SONGS];
    size_t count;
    size_t selected;
} ICX360_Catalog;

/* Manifest lines: display name|chart JSON|instrumental OGG|optional vocals OGG */
int icx360_catalog_parse(ICX360_Catalog *catalog, const char *text, size_t length);
int icx360_catalog_load(ICX360_Catalog *catalog, const char *library,
                        const char *manifest_path);
void icx360_catalog_move(ICX360_Catalog *catalog, int direction);
const ICX360_CatalogEntry *icx360_catalog_selected(const ICX360_Catalog *catalog);

#endif
