#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

void init_store(Store *s) {
    s->products = NULL;
    s->carts = NULL;
    s->next_batch_id = 1;

    s->promo.active = 0;
    s->promo.product_a[0] = '\0';
    s->promo.product_b[0] = '\0';
    s->promo.required_quantity = 0;
    s->promo.discount_percent = 0;

    s->revenue = 0;
    s->cogs = 0;
    s->gift_cost = 0;
}

void clear_carts(Store *s) {
    Cart *c = s->carts;

    while (c) {
        Cart *n = c->next;
        CartItem *i = c->items;

        while (i) {
            CartItem *j = i->next;
            free(i);
            i = j;
        }

        free(c);
        c = n;
    }

    s->carts = NULL;
}

void free_store(Store *s) {
    clear_carts(s);

    Product *p = s->products;

    while (p) {
        Product *n = p->next;
        Batch *b = p->batch_head;

        while (b) {
            Batch *q = b->next;
            free(b);
            b = q;
        }

        free(p);
        p = n;
    }

    s->products = NULL;
}

Product *find_product(Store *s, const char *id) {
    Product *p = s->products;

    while (p) {
        int c = strcmp(p->id, id);

        if (!c) {
            return p;
        }

        if (c > 0) {
            break;
        }

        p = p->next;
    }

    return NULL;
}

Product *create_product(
    Store *s,
    const char *id,
    const char *name
) {
    if (find_product(s, id)) {
        return NULL;
    }

    Product *p = malloc(sizeof *p);

    if (!p) {
        return NULL;
    }

    strcpy(p->id, id);
    strcpy(p->name, name);

    p->price = -1;
    p->stock = 0;
    p->batch_head = NULL;
    p->batch_tail = NULL;

    Product **at = &s->products;

    while (*at && strcmp((*at)->id, id) < 0) {
        at = &(*at)->next;
    }

    p->next = *at;
    *at = p;

    return p;
}

int add_batch(
    Product *p,
    int bid,
    int qty,
    int cost
) {
    Batch *b = malloc(sizeof *b);

    if (!b) {
        return 0;
    }

    b->batch_id = bid;
    b->quantity = qty;
    b->unit_cost = cost;
    b->next = NULL;

    if (p->batch_tail) {
        p->batch_tail->next = b;
    } else {
        p->batch_head = b;
    }

    p->batch_tail = b;
    p->stock += qty;

    return 1;
}

int consume_stock(
    Product *p,
    int qty,
    int *cost
) {
    int rem = qty;
    *cost = 0;

    if (p->stock < qty) {
        return 0;
    }

    while (rem) {
        Batch *b = p->batch_head;

        int take = b->quantity < rem
            ? b->quantity
            : rem;

        *cost += take * b->unit_cost;

        b->quantity -= take;
        rem -= take;
        p->stock -= take;

        if (!b->quantity) {
            p->batch_head = b->next;

            if (!p->batch_head) {
                p->batch_tail = NULL;
            }

            free(b);
        }
    }

    return 1;
}