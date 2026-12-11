/* diag.c — generated from diag.k by cgen, C11 profile. */
#include "diag.h"
#line 1 "diag.k"
















const KDiagEntry diag_table[K_DIAG_COUNT] = {
#define K_DIAG_ROW(NAME, ID, SEV) [K_DIAG_##NAME] = { ID, SEV },
    K_DIAG_TOOL(K_DIAG_ROW)
    K_DIAG_CATALOG(K_DIAG_ROW)
#undef K_DIAG_ROW
};





static const char *const diag_messages[K_DIAG_COUNT] = {
#define K_DIAG_MESSAGE_ROW(NAME, TEXT) [K_DIAG_##NAME] = TEXT,
    K_DIAG_MESSAGES(K_DIAG_MESSAGE_ROW)
#undef K_DIAG_MESSAGE_ROW
};




const char *diag_message(KDiagId id) {
    return diag_messages[id] != NULL ? diag_messages[id] : "the tool reports this condition; its message is not written yet";
}

void diag_init(KDiagnosticSink *s, KDiagnostic *storage, size_t cap) {
    s->items = storage;
    s->cap = storage != NULL ? cap : 0;
    s->len = 0;
    for (int k = 0; k < K_SEVERITY_COUNT; ++k) s->count[k] = 0;
}

static bool diag_muted[K_DIAG_COUNT];
static bool diag_werror_on;


bool diag_by_name(const char *name, KDiagId *id) {
    for (int i = 0; i < K_DIAG_COUNT; ++i)
        if (strcmp(diag_table[i].name, name) == 0) { *id = (KDiagId)i; return true; }
    return false;
}



void diag_mute(KDiagId id) { diag_muted[id] = true; }
void diag_werror(bool on) { diag_werror_on = on; }

void diag_emit(KDiagnosticSink *s, KDiagId id, keel_slice_char at, KDiagArgs args) {
    if (s == NULL) return;
    KSeverity sev = diag_table[id].severity;
    if (sev != K_ERROR && diag_muted[id]) return;
    if (sev == K_WARNING && diag_werror_on) sev = K_ERROR;
    s->count[sev]++;
    if (s->len < s->cap) {
        s->items[s->len++] = (KDiagnostic){ id, sev, at, args };
    }
}

size_t diag_count(const KDiagnosticSink *s, KSeverity sev) {
    return s != NULL ? s->count[sev] : 0;
}


keel_slice_char diag_text(const char *s) {
    return (keel_slice_char){ strlen(s), (char *)s };
}
