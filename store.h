#ifndef STORE_H
#define STORE_H

typedef struct Batch {
    int batch_id, quantity, unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[16], name[32];
    int price, stock;
    Batch *batch_head, *batch_tail;
    struct Product *next;
} Product;

typedef struct Promo {
    int active;
    char product_a[16];
    int required_quantity;
    char product_b[16];
    int discount_percent;
} Promo;

typedef struct CartItem {
    char product_id[16];
    int quantity;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char id[16];
    CartItem *items;
    struct Cart *next;
} Cart;

typedef struct Store {
    Product *products;
    Cart *carts;
    int next_batch_id;
    Promo promo;
    int revenue, cogs, gift_cost;
} Store;

void init_store(Store *s);
void free_store(Store *s);
void clear_carts(Store *s);

Product *find_product(Store *s, const char *id);
Product *create_product(Store *s, const char *id, const char *name);

int add_batch(Product *p, int bid, int qty, int cost);
int consume_stock(Product *p, int qty, int *cost);

int import_file(Store *s, const char *filename);
int save_file(Store *s, const char *filename);
int load_file(Store *s, const char *filename);

Cart *find_cart(Store *s, const char *id);
int create_cart(Store *s, const char *id);

int add_to_cart(
    Store *s,
    const char *cid,
    const char *pid,
    int qty,
    int *new_total
);

int checkout(Store *s, const char *cid, FILE *out);

#endif