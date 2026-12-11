/*
   FILE: diag.k
   DESC: The diagnostics sink (diag-design §2-§4)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/diag.k — the diagnostics sink (diag-design §2-§4). The engine
 * accumulates; tool/report.k prints. engine/: no I/O, no allocation — the
 * caller gives the storage. Types and tables are in diag_types.h. */
module diag;
import_c "engine/diag_types.h";
import_c <string.h>;
import_c "engine/diag_messages.def";

/* Name and severity come from the catalog; nothing here can disagree with it. */
pub const KDiagEntry table[K_DIAG_COUNT] = {
#define K_DIAG_ROW(NAME, ID, SEV) [K_DIAG_##NAME] = { ID, SEV },
    K_DIAG_TOOL(K_DIAG_ROW)
    K_DIAG_CATALOG(K_DIAG_ROW)
#undef K_DIAG_ROW
};

/* The messages say what was found and, when there is one, the correct form
   [G2]. They are written in tools/cgen/diag-messages.md and generated into
   diag_messages.def; a diagnostic with no message there is one the
   implementation does not emit yet. */
static const char *const messages[K_DIAG_COUNT] = {
#define K_DIAG_MESSAGE_ROW(NAME, TEXT) [K_DIAG_##NAME] = TEXT,
    K_DIAG_MESSAGES(K_DIAG_MESSAGE_ROW)
#undef K_DIAG_MESSAGE_ROW
};

/* The message: what was found and, when there is one, the correct form [G2].
   Each %s takes the next argument. A diagnostic whose message is not written
   yet says so. */
pub const char *message(KDiagId id) {
    return messages[id] != NULL ? messages[id] : "the tool reports this condition; its message is not written yet";
}

pub void init(KDiagnosticSink *s, KDiagnostic *storage, size_t cap) {
    s->items = storage;
    s->cap = storage != NULL ? cap : 0;
    s->len = 0;
    for (int k = 0; k < K_SEVERITY_COUNT; ++k) s->count[k] = 0;
}

static bool muted[K_DIAG_COUNT];
static bool werror_on;

/* The id of the diagnostic called `name` (the kebab-case of the table); false when there is none. */
pub bool by_name(const char *name, KDiagId *id) {
    for (int i = 0; i < K_DIAG_COUNT; ++i)
        if (strcmp(table[i].name, name) == 0) { *id = (KDiagId)i; return true; }
    return false;
}

/* The command line's policy (tool spec §7): `-Wno-<name>` mutes a warning or an info (an error stays);
 * `-Werror` makes every warning an error, and does not reach an info. Set before the first emission. */
pub void mute(KDiagId id) { muted[id] = true; }
pub void werror(bool on) { werror_on = on; }

pub void emit(KDiagnosticSink *s, KDiagId id, keel_slice_char at, KDiagArgs args) {
    if (s == NULL) return;
    KSeverity sev = table[id].severity;
    if (sev != K_ERROR && muted[id]) return;
    if (sev == K_WARNING && werror_on) sev = K_ERROR;
    s->count[sev]++;
    if (s->len < s->cap) {
        s->items[s->len++] = (KDiagnostic){ id, sev, at, args };
    }
}

pub size_t count(const KDiagnosticSink *s, KSeverity sev) {
    return s != NULL ? s->count[sev] : 0;
}

/* a view of a NUL-terminated static string, for a message argument */
pub keel_slice_char text(const char *s) {
    return (keel_slice_char){ strlen(s), (char *)s };
}
