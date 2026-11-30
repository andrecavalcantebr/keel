/* holder_box_id_Id.h — generated from holder.k by cgen, C23 profile. */
#ifndef HOLDER_BOX_ID_ID_H
#define HOLDER_BOX_ID_ID_H

#include "holder_box_id_Id.type.h"

#line 5 "holder.k"
static inline holder_box_id_Id holder_box_id_Id_make(id_Id *p);
static inline bool holder_box_id_Id_ok(holder_box_id_Id b);

#line 5 "holder.k"
static inline holder_box_id_Id holder_box_id_Id_make(id_Id *p) { return (holder_box_id_Id){p}; }
static inline bool holder_box_id_Id_ok(holder_box_id_Id b) { return b.ptr != NULL; }

#endif /* HOLDER_BOX_ID_ID_H */
