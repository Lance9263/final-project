#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

int main(void) {
    Store s;
    char line[130];

    init_store(&s);

    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;

        char *cmd = strtok(line, " ");

        if (!cmd) {
            continue;
        }

        char *a = strtok(NULL, " ");

        if (!strcmp(cmd, "QUIT")) {
            free_store(&s);
            puts("BYE");
            return 0;
        }

        if (!strcmp(cmd, "IMPORT")) {
            int n = import_file(&s, a ? a : "");

            if (n < 0) {
                puts("ERR FILE_OPEN");
            } else {
                printf("OK IMPORT %d\n", n);
            }
        }

        else if (!strcmp(cmd, "PRICE")) {
            char *v = strtok(NULL, " ");

            Product *p = a ? find_product(&s, a) : NULL;

            if (!p) {
                puts("ERR NO_PRODUCT");
            } else {
                p->price = atoi(v);

                printf(
                    "OK PRICE %s %d\n",
                    a,
                    p->price
                );
            }
        }

        else if (!strcmp(cmd, "PROMO")) {
            char *n = strtok(NULL, " ");
            char *b = strtok(NULL, " ");
            char *pct = strtok(NULL, " ");

            if (a && n && b && pct) {
                s.promo.active = 1;
                strcpy(s.promo.product_a, a);
                s.promo.required_quantity = atoi(n);
                strcpy(s.promo.product_b, b);
                s.promo.discount_percent = atoi(pct);

                puts("OK PROMO");
            }
        }

        else if (!strcmp(cmd, "CART")) {
            if (a && create_cart(&s, a)) {
                printf("OK CART %s\n", a);
            } else {
                puts("ERR");
            }
        }

        else if (!strcmp(cmd, "ADD")) {
            char *pid = strtok(NULL, " ");
            char *q = strtok(NULL, " ");

            if (!a || !pid || !q) {
                puts("ERR");
                continue;
            }

            int total = 0;

            int r = add_to_cart(
                &s,
                a,
                pid,
                atoi(q),
                &total
            );

            if (r == 1) {
                printf(
                    "OK ADD %s %s %d\n",
                    a,
                    pid,
                    total
                );
            } else if (r == -1) {
                puts("ERR NO_CART");
            } else if (r == -2) {
                puts("ERR NO_PRODUCT");
            } else {
                puts("ERR");
            }
        }

        else if (!strcmp(cmd, "CHECKOUT")) {
            checkout(&s, a ? a : "", stdout);
        }

        else if (!strcmp(cmd, "QUERY")) {
            Product *p = a ? find_product(&s, a) : NULL;

            if (!p) {
                puts("ERR NO_PRODUCT");
                continue;
            }

            printf(
                "QUERY %s %s ",
                p->id,
                p->name
            );

            if (p->price < 0) {
                printf("price=none ");
            } else {
                printf("price=%d ", p->price);
            }

            printf("stock=%d\n", p->stock);

            for (
                Batch *b = p->batch_head;
                b;
                b = b->next
            ) {
                printf(
                    "  #%d qty=%d cost=%d\n",
                    b->batch_id,
                    b->quantity,
                    b->unit_cost
                );
            }
        }

        else if (!strcmp(cmd, "REPORT")) {
            puts("REPORT");

            for (
                Product *p = s.products;
                p;
                p = p->next
            ) {
                if (p->stock > 0) {
                    int val = 0;

                    for (
                        Batch *b = p->batch_head;
                        b;
                        b = b->next
                    ) {
                        val += b->quantity * b->unit_cost;
                    }

                    printf(
                        "  %s stock=%d value=%d\n",
                        p->id,
                        p->stock,
                        val
                    );
                }
            }

            printf(
                "REVENUE %d\n"
                "COGS %d\n"
                "GIFTCOST %d\n"
                "PROFIT %d\n",
                s.revenue,
                s.cogs,
                s.gift_cost,
                s.revenue - s.cogs - s.gift_cost
            );
        }

        else if (!strcmp(cmd, "SAVE")) {
            if (!a || !save_file(&s, a)) {
                puts("ERR FILE_OPEN");
            } else {
                puts("OK SAVE");
            }
        }

        else if (!strcmp(cmd, "LOAD")) {
            if (!a || !load_file(&s, a)) {
                puts("ERR FILE_OPEN");
            } else {
                puts("OK LOAD");
            }
        }
    }

    free_store(&s);

    return 0;
}