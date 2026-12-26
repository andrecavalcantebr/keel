<!--
   FILE: P-genericos-diagnostico-perdido.md
   DESC: achado P, o erro que só aparece com os argumentos não é diagnosticado no genérico
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# P. Um erro dentro do corpo de um genérico chega cru ao C

**Situação:** aberto; o compilador C recusa, mas sem diagnóstico do cgen.
**Origem:** conserto do achado O, 2026-12-25.

```keel
module gg type T;
import keel.slice as slice;
pub modifier st byref { T *a; size_t n; }
pub inline size_t bad(st *s) {
    slice.slice T v = slice.from(s->a, s->n);   /* falta o T: slice.from(T, s->a, s->n) */
    return slice.length(v);
}
```

```plain
gg.k:5:23: error: 'slice' undeclared (first use in this function)
```

Num módulo comum, a mesma linha dá `not-a-container-expression`.

**Causa.** O genérico é conferido uma vez como modelo, com `T` opaco, e ali o tipo de
`s->a` não é conhecido. Ele é lido de novo com os argumentos de cada instância, e os
diagnósticos dessa segunda leitura são descartados (`tool/stop_gen.k`).

**Também sai cru, em qualquer módulo:** o índice sobre um elemento que é contêiner
(`bb[0][1]`) e sobre o resultado de uma chamada (`slice.from(i32, a, n)[1]`). O
compilador C recusa os dois.

**Contorno.** Um local para o contêiner do meio.
