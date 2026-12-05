#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

int import_file(Store *s, const char *fn) {
    FILE *f = fopen(fn, "r");

    if (!f) {
        return -1;
    }

    char line[130];
    int count = 0;

    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;

        char *a = strstr(line, "###");

        if (!a) {
            continue;
        }

        *a = 0;

        char *id = line;
        char *name = a + 3;

        char *b = strstr(name, "@@@");

        if (!b) {
            continue;
        }

        *b = 0;

        char *c = strstr(b + 3, "&&&");

        if (!c) {
            continue;
        }

        *c = 0;

        int q = atoi(b + 3);
        int cost = atoi(c + 3);

        Product *p = find_product(s, id);

        if (!p) {
            p = create_product(s, id, name);
        }

        if (!p || !add_batch(p, s->next_batch_id, q, cost)) {
            fclose(f);
            return -2;
        }

        s->next_batch_id++;
        count++;
    }

    fclose(f);

    return count;
}

int save_file(Store *s, const char *fn) {
    FILE *f = fopen(fn, "w");

    if (!f) {
        return 0;
    }

    int pc = 0;
    int bc = 0;

    for (Product *p = s->products; p; p = p->next) {
        pc++;

        for (Batch *b = p->batch_head; b; b = b->next) {
            bc++;
        }
    }

    fprintf(
        f,
        "NEXT_BATCH %d\nPRODUCTS %d\n",
        s->next_batch_id,
        pc
    );

    for (Product *p = s->products; p; p = p->next) {
        fprintf(f, "%s %d\n%s\n", p->id, p->price, p->name);
    }

    fprintf(f, "PROMO %d\n", s->promo.active ? 1 : 0);

    if (s->promo.active) {
        fprintf(
            f,
            "%s %d %s %d\n",
            s->promo.product_a,
            s->promo.required_quantity,
            s->promo.product_b,
            s->promo.discount_percent
        );
    }

    fprintf(
        f,
        "TOTALS %d %d %d\nBATCHES %d\n",
        s->revenue,
        s->cogs,
        s->gift_cost,
        bc
    );

    for (Product *p = s->products; p; p = p->next) {
        for (Batch *b = p->batch_head; b; b = b->next) {
            fprintf(
                f,
                "%s %d %d %d\n",
                p->id,
                b->batch_id,
                b->quantity,
                b->unit_cost
            );
        }
    }

    fclose(f);

    return 1;
}

int load_file(Store *s, const char *fn) {
    FILE *f = fopen(fn, "r");

    if (!f) {
        return 0;
    }

    Store t;
    init_store(&t);

    char line[130];
    char id[16];
    char name[32];

    int n, x, y, z;

    if (!fgets(line, sizeof line, f)) {
        goto bad;
    }

    sscanf(line, "NEXT_BATCH %d", &t.next_batch_id);

    if (!fgets(line, sizeof line, f)) {
        goto bad;
    }

    sscanf(line, "PRODUCTS %d", &n);

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof line, f)) {
            goto bad;
        }

        sscanf(line, "%15s %d", id, &x);

        if (!fgets(name, sizeof name, f)) {
            goto bad;
        }

        name[strcspn(name, "\r\n")] = 0;

        if (!create_product(&t, id, name)) {
            goto bad;
        }

        find_product(&t, id)->price = x;
    }

    if (!fgets(line, sizeof line, f)) {
        goto bad;
    }

    sscanf(line, "PROMO %d", &n);

    if (n) {
        if (!fgets(line, sizeof line, f)) {
            goto bad;
        }

        if (
            sscanf(
                line,
                "%15s %d %15s %d",
                t.promo.product_a,
                &t.promo.required_quantity,
                t.promo.product_b,
                &t.promo.discount_percent
            ) != 4
        ) {
            goto bad;
        }

        t.promo.active = 1;
    }

    if (!fgets(line, sizeof line, f)) {
        goto bad;
    }

    if (
        sscanf(
            line,
            "TOTALS %d %d %d",
            &t.revenue,
            &t.cogs,
            &t.gift_cost
        ) != 3
    ) {
        goto bad;
    }

    if (!fgets(line, sizeof line, f)) {
        goto bad;
    }

    sscanf(line, "BATCHES %d", &n);

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof line, f)) {
            goto bad;
        }

        if (
            sscanf(
                line,
                "%15s %d %d %d",
                id,
                &x,
                &y,
                &z
            ) != 4
        ) {
            goto bad;
        }

        Product *p = find_product(&t, id);

        if (!p || !add_batch(p, x, y, z)) {
            goto bad;
        }
    }

    fclose(f);

    free_store(s);
    *s = t;

    return 1;

bad:
    fclose(f);
    free_store(&t);

    return 0;
}