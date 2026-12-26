<!--
   FILE: T-vetor-c-de-conteineres.md
   DESC: achado T: o elemento de um vetor C de contêineres não é visto como contêiner
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# T. Elemento de um vetor C de contêineres

**Situação:** aberto; diagnóstico enganoso.
**Origem:** conserto do K, 2026-12-26.

```keel
module t;
import keel.slice as slice;
pub typedef struct { slice.slice i32 sub[2]; } h;
pub size_t f(h *x) { return slice.length(x->sub[1]); }
```

O cgen responde `not-a-container-expression` para `x->sub[1]`, e o mesmo para um local
`slice.slice i32 loc[2]`. O índice é lido como o do contêiner, e não como o do vetor C que
o guarda.

**Contorno.** Declarar o vetor com `array`: `array slice.slice i32 sub[2];`.
