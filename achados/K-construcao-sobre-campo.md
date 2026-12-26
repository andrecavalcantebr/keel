<!--
   FILE: K-construcao-sobre-campo.md
   DESC: achado K, o que resta: foreach e walk sobre contêiner guardado num campo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# K. `foreach` e `walk` sobre um contêiner guardado num campo

**Situação:** aberto; limite do emissor, com diagnóstico. `x->campo[i]` e
`x->campo[a..b]` foram fechados em 2026-12-25.
**Origem:** Fase 0 da 0.5.0, 2026-11-27.

```keel
module k;
import keel.slice as slice;
pub typedef struct { slice.slice i32 campo; } h;
pub i32 f(h *x) {
    i32 t = 0;
    walk (i32 *p, slice.cursor c : x->campo) { t += *p; }
    return t;
}
```

```plain
k.k:6:5: error: the emitter does not cover this construction yet (at `walk`) [implementation-limit]
```

O mesmo limite vale para uma expressão (`foreach (i32 e, size_t i : v[1..])`).

**Contorno.** Copiar a vista para um local (`slice.slice i32 v = x->campo;`).
