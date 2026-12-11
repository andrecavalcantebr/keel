/* stock.c — generated from stock.k by cgen, C11 profile. */
#include "stock.h"
#include "coll_stack_stock_Item.h"
#line 1 "stock.k"







int stock_main(int argc, char **argv) {
    stock_Item v[2];
    coll_stack_stock_Item s;
    s.cap = 2; s.len = 0; s.ptr = v;
    stock_Item a = { 7 };

    if (!coll_stack_stock_Item_push(&s, a)) return 1;
    if (coll_stack_stock_Item_length(&s) != 1) return 2;
    return 0;
}
#line 13 "coll.k"
bool coll_stack_stock_Item_push(coll_stack_stock_Item *s, stock_Item v) {
    if (s->len == s->cap) return false;
    s->ptr[s->len++] = v;
    return true;
}
