<!--
   FILE: L-verbo-com-dois-modificadores.md
   DESC: achado L, verbo cuja assinatura cita dois modificadores do módulo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L. Verbo que cita dois modificadores do próprio módulo

**Situação:** aberto; bug do cgen.
**Origem:** `tensor` da `hull`, 2026-12-10. **Reconferido:** 2026-12-25, `4c01207a`.

```keel
module p5 type T;
pub modifier link byref { T *a; }
pub modifier idx byref { size_t i; T *b; }
pub inline T *point(link *l, idx *x) { return l->a + x->i; }
```

```keel
module u5;
import p5 as p5;
pub i32 g(p5.link i32 *l, p5.idx i32 *x) { return *p5.point(l, x); }
```

O cgen não diz nada. A chamada sai como `p5_link_i32_point`, mas a função não é
emitida em nenhuma das duas instâncias (`k_em_other_modifier`), e o compilador C
acusa `implicit declaration of function`.

**Esperado.** A função emitida na instância do primeiro parâmetro ou, enquanto o
emissor não a cobrir, `implementation-limit`.

**Contorno.** Passar os campos do segundo modificador em vez dele.
