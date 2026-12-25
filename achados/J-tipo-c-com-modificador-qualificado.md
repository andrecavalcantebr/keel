<!--
   FILE: J-tipo-c-com-modificador-qualificado.md
   DESC: achado J, unknown-argument-type não cobre a forma qualificada
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# J. `unknown-argument-type` não cobre o modificador qualificado

**Situação:** aberto; bug do cgen (resto do achado B, fechado em 2026-12-10).
**Origem:** porte do cgen. **Reconferido:** 2026-12-25, `4c01207a`.

Com `typedef struct { int a; } CLex;` em `cl.h`:

```keel
module p4;
import keel.buffer as buffer;
import_c "cl.h";
pub int f(buffer.buffer CLex *b) { return (int)buffer.length(b); }
```

O cgen não diz nada, e o C gerado não compila:

```plain
p4.k:4:10: error: unknown type name 'keel_buffer'
```

**Esperado.** `unknown-argument-type` (spec §4.2, desde 0.6.0), como já acontece com
a forma sem qualificador (`buffer CLex *b`).

**Contorno.** Declarar o tipo em keel, com `typedef`.
