<!--
   FILE: R-nome-nu-de-struct-sem-typedef.md
   DESC: achado R, o nome nu de um struct sem typedef como argumento de tipo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# R. O nome nu de um `struct` sem `typedef` chega cru ao C

**Situação:** aberto; falta consertar.
**Origem:** sondas do achado H, 2026-12-25.

```keel
module d2;
import keel.slice as slice;
pub struct Ok { i32 v; };
pub typedef struct { slice.slice Ok kids; } T;
```

`Ok` sozinho não é tipo em C, porque só a tag foi declarada. O cgen aceita, e o erro
aparece longe da causa:

```plain
keel/slice.k:19:47: error: unknown type name 'd2_Ok'
```

**Contorno.** `slice.slice struct Ok`, que funciona, ou `pub typedef struct { … } Ok;`.
