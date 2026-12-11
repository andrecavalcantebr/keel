/* coll_stack_stock_Item.h — generated from coll.k by cgen, C23 profile. */
#ifndef COLL_STACK_STOCK_ITEM_H
#define COLL_STACK_STOCK_ITEM_H

#include "coll_stack_stock_Item.type.h"
#include "stock.type.h"

#line 10 "coll.k"
static inline size_t coll_stack_stock_Item_length(coll_stack_stock_Item *s);
#line 13 "coll.k"
bool coll_stack_stock_Item_push(coll_stack_stock_Item *s, stock_Item v);

#line 10 "coll.k"
static inline size_t coll_stack_stock_Item_length(coll_stack_stock_Item *s) { return s->len; }

#endif /* COLL_STACK_STOCK_ITEM_H */
