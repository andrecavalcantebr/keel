<!--
   FILE: M-cursor-de-modulo-especializado.md
   DESC: achado M, cursor-type-mismatch ausente num módulo que especializa o walk
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# M. O cursor do `walk` não é conferido num módulo que especializa os verbos

**Situação:** aberto; diagnóstico ausente, baixa prioridade.
**Origem:** Fase 0 da 0.5.0, 2026-11-27. **Reconferido:** 2026-12-25, `4c01207a`.

```keel
module p9;
import keel.slice as slice;
pub typedef struct { size_t i; } cur;
pub typedef slice.slice i32 lista;
pub inline cur begin(lista s) { (void)s; return (cur){0}; }
pub inline bool has_next(lista s, cur *c) { return c->i < s.len; }
pub inline i32 *next(lista s, cur *c) { return &s.ptr[c->i++]; }
pub i32 f(lista l) { i32 t = 0; walk (i32 *p, slice.cursor c : l) { t += *p; } return t; }
```

O cursor escrito é `slice.cursor`, e o `begin` do módulo devolve `cur`. O cgen não
acusa, e o compilador C diz `invalid initializer`.

**Esperado.** `cursor-type-mismatch`, que hoje confere só o `begin` da instância.
