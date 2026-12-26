<!--
   FILE: Q-campo-ponteiro-a-funcao.md
   DESC: achado Q, o parâmetro de um campo ponteiro a função
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# Q. O parâmetro de um campo ponteiro a função não é traduzido

**Situação:** aberto; falta consertar.
**Origem:** sondas do achado H, 2026-12-25.

```keel
module sf;
import geo as geo;                        // pub typedef struct { i32 x; } P;
pub typedef struct { u32 (*f)(geo.P *p); } S;
```

O tipo de outro módulo na lista de parâmetros vai ao C como está no `.k`:

```plain
sf.k:3:35: error: expected ')' before '.' token
```

O mesmo acontece num campo de `modifier`.

**Contorno.** Um `typedef` do ponteiro a função, no módulo do tipo.
