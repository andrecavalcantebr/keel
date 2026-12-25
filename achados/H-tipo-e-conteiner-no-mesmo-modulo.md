<!--
   FILE: H-tipo-e-conteiner-no-mesmo-modulo.md
   DESC: achado H, tipo e contêiner dele por valor no mesmo módulo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# H. Um tipo e um contêiner dele por valor no mesmo módulo

**Situação:** aberto; o normativo e o golden divergem, e falta decidir.
**Origem:** porte do cgen, 2026-12-25. **Conferido:** `4c01207a`.

```keel
module st;
import keel.buffer as buffer;
pub typedef struct { int a; } KLex;
pub typedef struct KTree { buffer.buffer KLex toks; int n; } KTree;
```

O cgen não diz nada, e o C gerado não compila:

```plain
keel/buffer.k:19:55: error: unknown type name 'st_KLex'
```

**Causa.** `st.type.h` inclui `keel_buffer_st_KLex.type.h`, que inclui de volta o
`st.type.h`, já guardado. Não é `layout-cycle`: `buffer` guarda um `T *`.

**Contorno.** O tipo em um módulo e o contêiner em outro, como `storage.k` e
`tree.k` no motor do cgen.

**A decidir.** O backend (§4.4, regra 3; §4.3.2, regra 2) manda escrever só a
declaração adiantada do tipo que aparece por ponteiro. O cgen inclui o `.type.h`
dele, e o `expected/` do golden 101 também (`coll_stack_stock_Item.type.h`).
Seguir a regra muda o emissor e o golden.
