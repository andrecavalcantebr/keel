/*
   FILE: names.k
   DESC: Names and symbol lookup of the engine
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module names;
import_c "engine/loader.h";
import_c "engine/ast_types.h";
import_c <stdint.h>;
import_c <string.h>;
import diag;
import lexer;
import token;
/* engine/names.k — names: the name of a keel symbol, normalized, resolved and mangled
 * (keel-spec §2.5; the C name of a symbol is module + `_` + name). Level 1: the C bodies
 * are the same, the names are the module's. No I/O, no allocation. */

pub size_t normalize(keel_slice_char source, keel_slice_char out) {
    KLexer lx; lexer.init(&lx,source,NULL); TKPpKind pp;
    bool identifier=true; size_t size=0;
    for(;;) {
        KToken t=lexer.next(&lx,&pp);
        if(!t.len)break;
        if(identifier ? !token.is_ident(t) : !token.is_punct(t,"."))return SIZE_MAX;
        if(t.len>out.len-size)return SIZE_MAX;
        memcpy(out.ptr+size,t.ptr,t.len);size+=t.len;identifier=!identifier;
    }
    return identifier?SIZE_MAX:size;
}


pub const char *primitive(keel_slice_char name) {
    char compact[4096];
    size_t n=normalize(name,(keel_slice_char){sizeof compact,compact});
    if(n!=SIZE_MAX)name=(keel_slice_char){n,compact};
    static const char *const words[]={"i8","u8","i16","u16","i32","u32","i64","u64","f16","bf16","f32","f64","char","bool","void","size_t","ptrdiff_t","uintptr_t"};
    static const char *const c_names[]={"int8_t","uint8_t","int16_t","uint16_t","int32_t","uint32_t","int64_t","uint64_t"};
    if(name.len>5&&memcmp(name.ptr,"keel.",5)==0){name.ptr+=5;name.len-=5;}
    for(size_t i=0;i<sizeof words/sizeof *words;i++)
        if(k_symtab_same_name(name,diag.text(words[i])))return words[i];
    for(size_t i=0;i<sizeof c_names/sizeof *c_names;i++)
        if(k_symtab_same_name(name,diag.text(c_names[i])))return words[i];
    return NULL;
}
pub bool c_arith_word(KToken t) {
    static const char *const words[]={"signed","unsigned","short","long","int","float","double"};
    for(size_t i=0;i<sizeof words/sizeof *words;i++)if(token.is_c_word_named(t,words[i]))return true;
    return false;
}
/* `unsigned char`, `long long`, ... as the keel type they stand for (spec §4.2, rule 3). `long`, alone or
   with `double`, is target-dependent and has none: NULL. */
pub const char *c_words_primitive(const KToken *w,size_t n) {
    int sg=0,un=0,sh=0,lg=0,in=0,ch=0,fl=0,db=0;
    for(size_t i=0;i<n;i++) {
        if(token.is_c_word_named(w[i],"signed"))sg++;
        else if(token.is_c_word_named(w[i],"unsigned"))un++;
        else if(token.is_c_word_named(w[i],"short"))sh++;
        else if(token.is_c_word_named(w[i],"long"))lg++;
        else if(token.is_c_word_named(w[i],"int"))in++;
        else if(token.is_c_word_named(w[i],"char"))ch++;
        else if(token.is_c_word_named(w[i],"float"))fl++;
        else if(token.is_c_word_named(w[i],"double"))db++;
        else return NULL;
    }
    if(n==1&&ch)return "char";
    if(n==1&&fl)return "f32";
    if(n==1&&db)return "f64";
    if(fl||db||sg+un>1||in>1)return NULL;
    if(ch)return n==2&&sg?"i8":n==2&&un?"u8":NULL;
    if(sh)return lg?NULL:un?"u16":"i16";
    if(lg)return lg==2?(un?"u64":"i64"):NULL;
    return un?"u32":"i32";
}
/* A qualifier may itself contain dots. Pick the longest spelling at each
   step and follow the original module, starting in the importing file. */
priv const KModule *walk_qualifier(const KSymbolTable *scope, keel_slice_char name,
                                   bool require_publication) {
    const KModule *owner = NULL;
    while (scope && name.len) {
        const KSymbol *best = NULL;
        size_t best_len = 0;
        for (size_t i = 0; i < scope->len; i++) {
            const KSymbol *entry = keel_buffer_KSymbol_ptr(scope, i);
            if (entry->kind != K_SYM_MODULE || !entry->origin ||
                (owner && !entry->published_import)) continue;

            char compact[4096];
            size_t len = entry->name.len;
            const char *spelling = entry->name.ptr;
            if (len > name.len || memcmp(spelling, name.ptr, len) != 0) {
                /* Only source spellings with trivia can differ after normalization. */
                if (len == entry->origin->name.len ||
                    !memchr(spelling, '.', len)) continue;
                len = normalize(entry->name, (keel_slice_char){sizeof compact, compact});
                spelling = compact;
            }
            if (len > name.len || len <= best_len || memcmp(spelling, name.ptr, len) != 0 ||
                (len < name.len && name.ptr[len] != '.')) continue;
            best = entry;
            best_len = len;
        }
        if (!best) return NULL;
        if (best_len == name.len) return !require_publication || owner ? best->origin : NULL;
        owner = best->origin;
        name.ptr += best_len + 1;
        name.len -= best_len + 1;
        scope = owner->ast ? owner->ast->symbols : NULL;
    }
    return NULL;
}

pub const KModule *module_qualifier(const KSymbolTable *table, keel_slice_char name,
                                    bool require_publication) {
    char compact[4096];
    size_t len = normalize(name, (keel_slice_char){sizeof compact, compact});
    return len == SIZE_MAX ? NULL : walk_qualifier(table, (keel_slice_char){len, compact}, require_publication);
}

pub const KSymbol *resolve_plain(const KSymbolTable *table, keel_slice_char name) {
    /* the owner's own self-qualifier placeholder (ast.k, K_SYM_MODULE with no `origin`) sits
       first in the table, ahead of anything the owner declares: a plain lookup would let it
       shadow a real declaration of the same name (`owner strview` with `typedef ... strview;`).
       It is a last resort, read only when no real symbol of that name exists. */
    const KSymbol *plain = NULL;
    for (size_t i = 0; i < table->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(table, i);
        if (!k_symtab_same_name(s->name, name)) continue;
        if (s->kind == K_SYM_MODULE && !s->origin) { if (!plain) plain = s; continue; }
        plain = s;
        break;
    }
    return plain;
}

pub const KSymbol *resolve(const KSymbolTable *table, keel_slice_char name) {
    char compact[4096];
    size_t len = normalize(name, (keel_slice_char){sizeof compact, compact});
    if (len == SIZE_MAX) return NULL;
    name = (keel_slice_char){len, compact};
    const KSymbol *plain = resolve_plain(table, name);
    if (plain && plain->kind != K_SYM_MODULE) return plain;

    size_t prefix = name.len;
    while (prefix && name.ptr[prefix - 1] != '.') prefix--;
    if (!prefix) return plain;
    prefix--;
    const KModule *owner = walk_qualifier(table, (keel_slice_char){prefix, name.ptr}, false);
    if (!owner && !plain) {
        /* the owner's own name qualifies its own symbols: the entry has no `origin` (see ast.collect) */
        keel_slice_char member = {name.len - prefix - 1, name.ptr + prefix + 1};
        for (size_t i = 0; i < table->len; i++) {
            const KSymbol *self = keel_buffer_KSymbol_ptr(table, i);
            char compact_self[4096];
            if (self->kind != K_SYM_MODULE || self->origin) continue;
            size_t slen = normalize(self->name, (keel_slice_char){sizeof compact_self, compact_self});
            if (slen != prefix || memcmp(compact_self, name.ptr, prefix) != 0) continue;
            const KSymbol *own = k_symtab_lookup(table, member);
            if (own && own->kind != K_SYM_MODULE) return own;
        }
    }
    if (owner) {
        keel_slice_char member = {name.len - prefix - 1, name.ptr + prefix + 1};
        for (size_t i = 0; i < owner->symbol_count; i++)
            if (k_symtab_same_name(owner->symbols[i].name, member)) return &owner->symbols[i];
    }
    return plain;
}
pub size_t mangle(const KSymbol *s,keel_slice_char out) {
    keel_slice_char owner=s->origin?s->origin->name:(keel_slice_char){0};
    bool prim=owner.len==4&&!memcmp(owner.ptr,"keel",4);
    size_t last=0;
    for(size_t i=0;i<owner.len;i++)if(owner.ptr[i]=='.')last=i+1;
    bool shorten=(s->kind==K_SYM_TYPE||s->kind==K_SYM_MODIFIER)&&k_symtab_same_name((keel_slice_char){owner.len-last,owner.ptr?owner.ptr+last:NULL},s->name);
    size_t n=0;
    if(!prim)for(size_t i=0;i<owner.len;i++){if(n<out.len)out.ptr[n]=owner.ptr[i]=='.'?'_':owner.ptr[i];n++;}
    if(!shorten||!owner.len||prim){
        if(n){if(n<out.len)out.ptr[n]='_';n++;}
        for(size_t i=0;i<s->name.len;i++){if(n<out.len)out.ptr[n]=s->name.ptr[i]=='.'?'_':s->name.ptr[i];n++;}
    }
    return n;
}
