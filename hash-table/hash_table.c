#include <stdlib.h>
#include <string.h>

#include "hash_table.h"
#include "prime.h"
#include "xmalloc.h"


#define HT_PRIME_1 151
#define HT_PRIME_2 163

/**
 * We will hold a reference to this pointer when we want to mark an item as deleted.
 */
static ht_item HT_DELETED_ITEM = {NULL, NULL};

static int HT_INTIIAL_SIZE = 50;
static float HT_LOAD_FACTOR_UP = 0.7;
static float HT_LOAD_FACTOR_DOWN = 0.1;

/**
 * Item factory method
 */
static ht_item *create_item(const char *key, const char *value)
{
    ht_item *item = malloc(sizeof(ht_item));
    item->key = key;
    item->value = value;
    return item;
}

static ht_hash_table *hash_table_new_sized(const int base_size)
{
    ht_hash_table *table = xmalloc(sizeof(ht_hash_table));
    table->base_size = base_size;

    table->size = next_prime(table->base_size);

    table->count = 0;
    table->items = xcalloc((size_t)table->size, sizeof(ht_item *));
    return table;
}

/**
 * Hash table factory method
 */
static ht_hash_table *create_table()
{
    return hash_table_new_sized(HT_INTIIAL_SIZE);
}

/**
 * Free item
 */
static void ht_del_item(ht_item *i)
{
    free(i->key);
    free(i->value);
    free(i);
}

/**
 * Free hash table including items
 */
static void del_table(ht_hash_table *table)
{
    for (size_t i = 0; i < table->size; i++)
    {
        ht_item *item = table->items[i];

        if (item != NULL)
        {
            free(item);
        }
    }

    free(table->items);
    free(table);
}

static void ht_resize(ht_hash_table *table, const int new_size)
{
    if (new_size < table->base_size)
    {
        return;
    }

    ht_hash_table *new_table = hash_table_new_sized(new_size);

    for (size_t i = 0; i < table->size; i++)
    {
        ht_item *item = table->items[i];
        if (item != NULL && item != &HT_DELETED_ITEM)
        {
            ht_insert(new_table, item->key, item->value);
        }
    }

    table->base_size = new_table->base_size;
    table->count = new_table->count;

    const int tmp_size = table->size;
    table->size = new_table->size;
    new_table->size = tmp_size;

    ht_item **tmp_items = table->items;
    table->items = new_table->items;
    new_table->items = tmp_items;

    del_table(new_table);
}

static void ht_resize_up(ht_hash_table *ht)
{
    const int new_size = ht->base_size * 2;
    ht_resize(ht, new_size);
}

static void ht_resize_down(ht_hash_table *ht)
{
    const int new_size = ht->base_size / 2;
    ht_resize(ht, new_size);
}

static int hash(const char *s, const int a, const int m)
{
    long h = 0;

    for (int i = 0; s[i] != '\0'; i++)
    {
        h = (h * a + (unsigned char)s[i]) % m;
    }

    return (int)h;
}


static int get_hash(const char *s, const int num_of_buckets, const int attempt)
{
    const int hash_a = hash(s, HT_PRIME_1, num_of_buckets);
    const int hash_b = hash(s, HT_PRIME_2, num_of_buckets);

    return (hash_a + attempt * (hash_b + 1)) % num_of_buckets;
}

void ht_insert(ht_hash_table *table, const char *key, const char *value)
{
    ht_item *item = create_item(key, value);
    int hash = get_hash(item->key, table->size, 0);
    int i = 0;

    ht_item *curr_item = table->items[i];
    while (curr_item != NULL && curr_item != &HT_DELETED_ITEM)
    {
        if (strcmp(curr_item->key, key) == 0)
        {
            ht_del_item(curr_item);
            table->items[i] = item;
            return;
        }

        hash = get_hash(curr_item->key, table->size, i);
        curr_item = table->items[i];
        i++;
    }
    table->items[i] = item;
    table->count++;

    // Calculate the % of fillment
    int load = table->count * 100 / table->size;

    if (load > HT_LOAD_FACTOR_UP)
    {
        ht_resize_up(table);
    }
}

char *ht_search(ht_hash_table *table, const char *key)
{
    int index = get_hash(key, table->size, 0);
    ht_item *item = table->items[index];
    int i = 1;

    while (item != NULL)
    {
        if (item != &HT_DELETED_ITEM && strcmp(item->key, key) == 0)
        {
            return item->value;
        }
        index = get_hash(key, table->size, i);
        item = table->items[index];
        i++;
    }

    return NULL;
}

void ht_delete(ht_hash_table *table, const char *key)
{
    int index = get_hash(key, table->size, 0);
    ht_item *item = table->items[index];

    int i = 1;
    while (item != NULL)
    {
        if (strcmp(item->key, key) == 0)
        {
            ht_del_item(item);
            table->items[index] = &HT_DELETED_ITEM;
        }
        index = get_hash(key, table->size, i);
        item = table->items[index];
        index++;
    }

    table->count--;
    int load = table->count * 100 / table->size;

    if (load < HT_LOAD_FACTOR_DOWN)
    {
        ht_resize_down(table);
    }
}

