<!--
   FILE: K-construcao-sobre-campo.md
   DESC: achado K, x[i] e walk sobre contêiner guardado num campo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# K. `x[i]` e `walk` sobre um contêiner guardado num campo

**Situação:** aberto; limite do emissor.
**Origem:** Fase 0 da 0.5.0, 2026-11-27. **Reconferido:** 2026-12-25, `4c01207a`.

```keel
module p1;
import keel.slice as slice;
pub typedef struct { slice.slice i32 campo; } h;
pub i32 f(h *x) { return x->campo[0]; }
```

```plain
p1.k:4:26: error: the emitter does not cover this construction yet (at `x`) [implementation-limit]
```

`walk (i32 *p, slice.cursor c : x->campo)` dá o mesmo, `(at 'walk')`.

**Contorno.** Copiar a vista para um local (`slice.slice i32 v = x->campo;`) ou
chamar o verbo (`slice.get(x->campo, 0)`); os dois compilam.
