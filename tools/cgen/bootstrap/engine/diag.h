/* diag.h — generated from diag.k by cgen, C11 profile. */
#ifndef DIAG_H
#define DIAG_H

#include "diag.type.h"

#line 10 "diag.k"
extern const KDiagEntry diag_table[K_DIAG_COUNT];
#line 30 "diag.k"
const char *diag_message(KDiagId id);
#line 34 "diag.k"
void diag_init(KDiagnosticSink *s, KDiagnostic *storage, size_t cap);
#line 45 "diag.k"
bool diag_by_name(const char *name, KDiagId *id);
#line 53 "diag.k"
void diag_mute(KDiagId id);
void diag_werror(bool on);
#line 56 "diag.k"
void diag_emit(KDiagnosticSink *s, KDiagId id, keel_slice_char at, KDiagArgs args);
#line 67 "diag.k"
size_t diag_count(const KDiagnosticSink *s, KSeverity sev);
#line 72 "diag.k"
keel_slice_char diag_text(const char *s);

#endif /* DIAG_H */
