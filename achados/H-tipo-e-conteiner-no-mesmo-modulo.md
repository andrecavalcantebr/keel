<!--
   FILE: H-tipo-e-conteiner-no-mesmo-modulo.md
   DESC: achado H, o que resta: typedef de escalar e contêiner dele no mesmo módulo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# H. Um `typedef` de escalar e um contêiner dele no mesmo módulo

**Situação:** aberto; falta decidir. O caso de `struct` e `union` foi fechado em
2026-12-25 com a declaração adiantada (backend §4.3.2, regra 2).
**Origem:** porte do cgen, 2026-12-25.

```keel
module s3;
import keel.slice as slice;
pub typedef u32 Id;
pub typedef struct { slice.slice Id items; } T;
```

O cgen não diz nada, e o C gerado não compila:

```plain
keel/slice.k:19:47: error: unknown type name 's3_Id'
```

**Causa.** O C não tem declaração adiantada para um escalar, um `enum`, um ponteiro
ou um vetor. O `.type.h` da instância inclui então o `s3.type.h`, que a inclui de
volta.

**Contorno.** O `typedef` em um módulo e o contêiner em outro.

**A decidir.** O C11 aceita repetir um `typedef` idêntico, e o backend já se vale
disso para os agregados (§4.3.1, regra 7). A instância pode escrever
`typedef u32 s3_Id;` no lugar do `#include`. Muda o golden 091 e pede uma frase no
backend. Um `enum` (`tags`) não tem essa saída.
