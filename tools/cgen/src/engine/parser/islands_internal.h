/*
   FILE: islands_internal.h
   DESC: Internal types of the island pass
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
#ifndef KEEL_ENGINE_PARSER_ISLANDS_INTERNAL_H

#define KEEL_ENGINE_PARSER_ISLANDS_INTERNAL_H


/* Internal to the module parser.islands (islands.k): the types and macros shared by its
 * functions. Not the API of the engine: nothing outside the module includes it. */
#include <stdint.h>

#include <string.h>

#include "engine/islands_types.h"

#include "engine/instances.h"

#include "engine/names.h"

#include "engine/parser/parser.h"


#define K_LOCALS_MAX 128

#define K_PARAMS_MAX 16

/* a written type, an arrow and a symbol of up to 255 characters (backend §2.1),
   with room for the marks */
#define K_DETAIL_MAX 1024


typedef struct {
    keel_slice_char name;
    KSpecifier spec;
    int pointers;               /* leading '*' of the declarator, or 1 for an array */
    int c_rank;                 /* the brackets of a C array (`slice i32 v[2]`), whose indices are C's */
    int depth;                  /* brace depth of the block that declared it */
    size_t decl_at;             /* token index of the declarator's name */
    int rank;                   /* dimensions of an `array`; 0 for anything else */
    keel_slice_char element;    /* an `array`'s element type, as written */
    keel_slice_char dims;       /* its dimensions, as written: `[2,3,4]` */
    bool global;                /* declared at file scope: also a name of the module */
    bool proto_param;           /* the protocol parameter of a function over a protocol, read in its
                                   protocol mode: its type is the concrete type (spec §4.14) */
    bool is_ref;                /* declared with `ref` */
    bool is_constexpr;          /* a block-level `constexpr` */
    keel_slice_char value;      /* its initializer, as written */
    /* provenance (spec §4.12): the symbols it depends on, by index among the
       locals, and its two states */
    int deps[8];
    int ndeps;
    bool local_origin;          /* depends on an automatic `array` of the function */
    bool invalid;
    bool told;                  /* its use after invalidation was reported */
    keel_slice_char invalid_by; /* the verb that invalidated it */
    size_t invalid_from;        /* the invalidation counts as a use only from this token on (the call's own
                                   arguments are evaluated before its effect) */
} Local;


#define K_TYPES_MAX 256

#define K_SYMBOL_MAX 256


typedef enum { KT_NONE, KT_PRIM, KT_NAMED, KT_MODIFIER, KT_ARRAY } KTypeKind;


/* What this pass knows of the type of an expression in container position (spec
   §2.2, `container`): built from the declarations it has seen, never from C.
   Types refer to their arguments and element by index in the pool of the
   resolution that made them. */
typedef struct {
    KTypeKind kind;
    const KModule *module;      /* the module that declares the modifier or the named type */
    keel_slice_char name;       /* the name it is declared with */
    int argc;
    int arg[K_SPEC_MAX_ARGS];   /* KT_MODIFIER: the arguments, in the order of the module line */
    int pointers;               /* stars between the type and the value */
    bool lvalue;                /* the value has an address: a name, an element, a field */
    bool is_const;              /* the declaration is `const`: the value, or what it points to when `pointers` */
    int c_rank;                 /* a C array of the type: the brackets still to index, one of the `pointers` */
    int rank;                   /* KT_ARRAY */
    keel_slice_char dims;
    int elem;                   /* KT_ARRAY: the element */
    char symbol[K_SYMBOL_MAX];  /* the C symbol of the type; empty when it cannot be named */
    const char *tag;            /* KT_PRIM: `struct`, `union` or `enum` when the argument is a tag the module declares (its C tag is the symbol) */
    keel_slice_char spell;      /* KT_PRIM: C spelling; a null pointer with nonzero length means qspell */
    const KSymbol *via;         /* the `typedef` this type was reached through, the outermost one: the chain of names (spec §5.1, rule 3) starts there */
    char qspell[K_SYMBOL_MAX];  /* owned C spelling, copied with the type */
} KType;


static inline keel_slice_char isl_kt_spell(const KType *type) {
    return type->spell.ptr ? type->spell : (keel_slice_char){ type->spell.len, (char *)type->qspell };
}



/* What a call, read without effects, says about its result (spec §4.12, rule 18):
   whether the result is a `child`, and of which symbols (the `parent` arguments,
   a call among them counted through what it borrows from). */
typedef struct CallProbe {
    int parents[K_PARAMS_MAX];
    int np;
    bool child;
    bool seen;
} CallProbe;


/* The instances the calls of the module take without writing them: a verb of `keel.array` over an
   element type, and a function over a protocol for a concrete type (spec §4.4, §4.14). Kept as flat
   type trees, outside the pool, until the closure (one translation at a time). */
#define K_SEED_MAX 48

typedef struct {
    int root; KClosureKind kind; char symbol[K_SYMBOL_MAX]; const KModule *module;
    /* K_CLOSURE_PROTOCOL_FUNCTION over a type that is not itself a generic instance (spec §4.14):
       that type's own module and C symbol (pooled), and the function's plain name */
    const KModule *concrete_module; size_t concrete_at, concrete_len; keel_slice_char fn_name;
} KSeed;

typedef struct {
    KType nodes[K_SEED_MAX * 6]; size_t node_count;
    KSeed items[K_SEED_MAX]; size_t count;
} KSeedTable;


typedef struct {
    KAst *ast;
    KDiagnosticSink *diag;
    KType types[K_TYPES_MAX];       /* the pool of the resolution under way */
    int type_count;
    int nest;
    Local locals[K_LOCALS_MAX];
    size_t local_count;
    Local globals[K_LOCALS_MAX];    /* what the file declares at file scope */
    size_t global_count;
    bool quiet;                     /* reading declarations, not printing islands */
    CallProbe *probe;               /* set: the call under way only reports its roles, it applies none */
    int depth;
    bool failed;
    bool check_draft_uses;       /* a draft reference prevents emitting C */
    bool draft_checks_only;     /* check a generic's shared functions without keeping islands */
    bool has_target;            /* an initializer is being read... */
    KSpecifier target;          /* ...of an object declared with this type */
    size_t par_open, par_close; /* the worker body of the `parallel` under way, or 0, 0 */
    keel_slice_char par_name;
    size_t cap_first, cap_end;  /* its capture list, tokens inside the parentheses */
    keel_slice_char par_names[16];  /* the `parallel`s of the function so far */
    size_t par_count;
    struct Surface *surface;    /* what each instance's verbs are, computed on demand (stage 4i) */
    size_t surface_count;
    struct {                    /* the `later` defers of the blocks open, for defer-later-shadowed */
        size_t at, body_first, body_end;
        int depth;
        keel_slice_char shadow;
        int shadow_depth;
        bool told;
    } later[16];
    size_t later_count;
    const KAstNode *fn;         /* the declaration being walked */
    struct { keel_slice_char name; int parent; size_t until; } pending[8];   /* products of a construction */
    size_t pending_count;
    /* instance mode (parser_islands_collect_instance): the file is a generic module read as
       one of its instances. The pool starts with the instance's type (index 0) and its
       arguments (1..argc); every resolution keeps them. */
    bool inst_mode;
    KType inst_types[K_SPEC_MAX_ARGS + 2];
    int inst_n;
    /* the instance of a function over a protocol (backend §5.19): the concrete
       type is at index 0 (a modifier's instance, or the family of `keel.array`),
       and the protocol parameter's value is at `proto_value` (the instance, a
       pointer to it when byref, or an `array` of one dimension) */
    bool proto_mode;
    /* the islands of a function over a protocol in a file that is emitted from its own islands
       (parser_islands_collect_instance, not generic): they are appended, not sorted in, so the
       file's islands keep their places and the caller restores the length */
    bool keep_islands;
    const KAst *proto_own;          /* the module of the concrete type */
    bool proto_array, proto_byref;
    KSeedTable seed;                /* the seeds of the calls; empty at the start of each collection */
} Ctx;


/* Whether a verb survives in an instance (spec §4.3, rules 12 and 13; parser
   §5): memoized by the instance's symbol and the verb's declaration. */
#define K_SURFACE_MAX 192

typedef struct Surface {
    char inst[K_SYMBOL_MAX];
    const KAstNode *fn;
    signed char state;          /* 0 being computed, 1 available, 2 unavailable */
    char cause[160];
} Surface;


typedef struct { char s[K_DETAIL_MAX]; size_t n; bool ok; } Text;


typedef struct { size_t first, end; } Range;
      /* tokens [first, end) */

typedef struct {
    bool is_type;               /* `type X` */
    bool is_array;              /* `array T v[size_t N]` */
    bool is_protocol;           /* `Proto [C] x`: a function over the protocol (spec §4.14) */
    KRole role;                 /* the role written before it (spec §4.12); with two, the one of `parent`/`child` */
    KRole inv;                  /* the second role, of `invalidates`/`consumes`, written beside a `parent`/`child` (rule 19) */
    bool bad_roles;             /* two roles of the same axis, or a repeated one: role-position */
    size_t lead;                /* the first token of its type: after the role words */
    bool pointer;               /* declared as pointer */
    bool is_fnptr;              /* `R (*f)(...)`: the pointer is the function's, not a datum's (rule 5 does not adapt it) */
    keel_slice_char base;       /* first type name of the parameter; the element of an array */
    size_t first, end;          /* its tokens, in the module that declares it */
} Param;


typedef struct {
    Param p[K_PARAMS_MAX];
    size_t n;
    bool found;
    bool overloaded;            /* declared in more than one arity (backend §2.1.1) */
    int rank_binder;            /* the vector accessor `size_t idx[static N]`: N's place among the
                                   `dim` binders, which names the rank suffix `_<N>` (§2.1.1, rule 6); -1 */
    bool producer;              /* returns the module's own type: `of`, `from`, `clone` (spec §4.4, item 1) */
    bool variadic;              /* the declaration ends in `, ...` (spec grammar, `params`): a call may
                                    carry more arguments than `n`, and rule 5 does not adapt them (they are
                                    not a declared parameter at all) */
    const KAstNode *fn;         /* the declaration found */
} Sig;

typedef enum { SHAPE_NAME, SHAPE_CONTAINER, SHAPE_C } Shape;

#define K_CLOSURE_MAX 64

/* the module whose verbs a construction over a `typedef`-declared container calls (spec §5.1, rule 3) */
typedef struct { char verbs[K_SYMBOL_MAX]; char inst[K_SYMBOL_MAX]; const KAst *home; } IslChain;


#endif
