<!--
   FILE: H-tipo-e-conteiner-no-mesmo-modulo.md
   DESC: achado H, o que resta: tags ou enum e contêiner dele no mesmo módulo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# H. Um `tags` e um contêiner dele no mesmo módulo

**Situação:** aberto; falta decidir. `struct`, `union` e `typedef` de escalar foram
fechados em 2026-12-25 (declaração adiantada e `typedef` repetido).
**Origem:** porte do cgen, 2026-12-25.

```keel
module s4;
import keel.slice as slice;
pub tags kind [A, B];
pub typedef struct { slice.slice kind items; } T;
```

O cgen não diz nada, e o C gerado não compila:

```plain
keel/slice.k:19:49: error: unknown type name 's4_kind'
```

O mesmo vale para `typedef enum { … } E;` e para o `typedef` de um ponteiro a função
ou de um vetor.

**Causa.** O C11 não tem declaração adiantada de `enum`. O `.type.h` da instância
inclui então o `s4.type.h`, que a inclui de volta.

**Contorno.** O `tags` em um módulo e o contêiner em outro.

**A decidir.** Se a forma ganha um diagnóstico do cgen, com esse contorno no hint.
