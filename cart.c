#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

Cart *find_cart(Store *s, const char *id) {
    for (Cart *c = s->carts; c; c = c->next) {
        if (!strcmp(c->id, id)) {
            return c;
        }
    }

    return NULL;
}

int create_cart(Store *s, const char *id) {
    if (find_cart(s, id)) {
        return 0;
    }

    int count = 0;

    for (Cart *c = s->carts; c; c = c->next) {
        count++;
    }

    if (count >= 10) {
        return 0;
    }

    Cart *c = malloc(sizeof *c);

    if (!c) {
        return 0;
    }

    strcpy(c->id, id);
    c->items = NULL;
    c->next = s->carts;
    s->carts = c;

    return 1;
}

int add_to_cart(
    Store *s,
    const char *cid,
    const char *pid,
    int qty,
    int *total
) {
    Cart *c = find_cart(s, cid);

    if (!c) {
        return -1;
    }

    if (!find_product(s, pid)) {
        return -2;
    }

    CartItem *i = c->items;

    while (i && strcmp(i->product_id, pid)) {
        i = i->next;
    }

    if (i) {
        if (i->quantity + qty > 1000) {
            return -3;
        }

        i->quantity += qty;
        *total = i->quantity;

        return 1;
    }

    i = malloc(sizeof *i);

    if (!i) {
        return -4;
    }

    strcpy(i->product_id, pid);
    i->quantity = qty;
    i->next = c->items;
    c->items = i;

    *total = qty;

    return 1;
}

static void close_cart(Store *s, Cart *c) {
    Cart **p = &s->carts;

    while (*p && *p != c) {
        p = &(*p)->next;
    }

    if (*p) {
        *p = c->next;
    }

    CartItem *i = c->items;

    while (i) {
        CartItem *n = i->next;
        free(i);
        i = n;
    }

    free(c);
}

int checkout(Store *s, const char *cid, FILE *out) {
    Cart *c = find_cart(s, cid);

    if (!c) {
        fprintf(out, "ERR NO_CART\n");
        return 0;
    }

    /* Check price and stock in product ID order */
    for (Product *p = s->products; p; p = p->next) {
        for (CartItem *i = c->items; i; i = i->next) {
            if (!strcmp(i->product_id, p->id)) {
                if (p->price < 0) {
                    fprintf(out, "ERR NO_PRICE\n");
                    close_cart(s, c);
                    return 0;
                }

                if (p->stock < i->quantity) {
                    fprintf(out, "ERR INSUFFICIENT %s\n", p->id);
                    close_cart(s, c);
                    return 0;
                }
            }
        }
    }

    /* Find the quantity of product A */
    int aq = 0;

    for (CartItem *i = c->items; i; i = i->next) {
        if (!strcmp(i->product_id, s->promo.product_a)) {
            aq = i->quantity;
        }
    }

    int total = 0;
    int cost = 0;

    /* Calculate total */
    for (Product *p = s->products; p; p = p->next) {
        for (CartItem *i = c->items; i; i = i->next) {
            if (!strcmp(i->product_id, p->id)) {
                int pct = (
                    s->promo.active &&
                    aq >= s->promo.required_quantity &&
                    !strcmp(p->id, s->promo.product_b)
                ) ? s->promo.discount_percent : 100;

                int sub = (
                    p->price * i->quantity * pct + 50
                ) / 100;

                total += sub;
            }
        }
    }

    fprintf(out, "RECEIPT %s\n", cid);

    /* Print receipt items */
    for (Product *p = s->products; p; p = p->next) {
        for (CartItem *i = c->items; i; i = i->next) {
            if (!strcmp(i->product_id, p->id)) {
                int disc = (
                    s->promo.active &&
                    aq >= s->promo.required_quantity &&
                    !strcmp(p->id, s->promo.product_b)
                );

                int pct = disc
                    ? s->promo.discount_percent
                    : 100;

                int sub = (
                    p->price * i->quantity * pct + 50
                ) / 100;

                if (disc) {
                    fprintf(
                        out,
                        "  %s x%d @%d *%d%% = %d\n",
                        p->id,
                        i->quantity,
                        p->price,
                        pct,
                        sub
                    );
                } else {
                    fprintf(
                        out,
                        "  %s x%d @%d = %d\n",
                        p->id,
                        i->quantity,
                        p->price,
                        sub
                    );
                }
            }
        }
    }

    fprintf(out, "TOTAL %d\n", total);

    /* Consume purchased stock using FIFO */
    for (Product *p = s->products; p; p = p->next) {
        for (CartItem *i = c->items; i; i = i->next) {
            if (!strcmp(i->product_id, p->id)) {
                int one = 0;
                consume_stock(p, i->quantity, &one);
                cost += one;
            }
        }
    }

    fprintf(out, "COST %d\n", cost);

    /* Give gifts */
    int gifts = total / 1000;
    int given = 0;
    int gcost = 0;

    for (int k = 0; k < gifts; k++) {
        Product *best = NULL;

        for (Product *p = s->products; p; p = p->next) {
            if (p->price >= 0 && p->stock > 0 && p->batch_head) {
                int margin = p->price - p->batch_head->unit_cost;

                if (
                    !best ||
                    margin < best->price - best->batch_head->unit_cost ||
                    (
                        margin == best->price - best->batch_head->unit_cost &&
                        strcmp(p->id, best->id) < 0
                    )
                ) {
                    best = p;
                }
            }
        }

        if (!best) {
            break;
        }

        int unit = best->batch_head->unit_cost;
        int one = 0;

        consume_stock(best, 1, &one);

        gcost += one;

        fprintf(out, "GIFT %s @%d\n", best->id, unit);

        given++;
    }

    if (!given) {
        fprintf(out, "GIFT none\n");
    }

    if (given < gifts) {
        fprintf(out, "GIFT_SHORT %d\n", gifts - given);
    }

    int profit = total - cost - gcost;

    fprintf(out, "PROFIT %d\n", profit);

    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += gcost;

    close_cart(s, c);

    return 1;
}