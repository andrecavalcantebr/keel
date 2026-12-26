<!--
   FILE: S-travessia-de-array-em-campo.md
   DESC: achado S: foreach sobre um array guardado num campo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# S. `foreach` sobre um `array` guardado num campo

**Situação:** aberto; limite do emissor, com diagnóstico. É o que restou do achado K.
**Origem:** conserto do K, 2026-12-26.

```keel
module s;
pub typedef struct { array i32 z[3]; } h;
pub i32 f(h *x) {
    i32 t = 0;
    foreach (i32 e, size_t i : x->z) t += e;
    return t;
}
```

O cgen responde `implementation-limit` no `foreach`.

**O que falta.** A regra 7 da §5.7 do backend diz que a travessia de um `array` não tem
temporário: `T v = arr[i];`. Para uma variável isso basta, porque um `array` não é
reatribuído. Para `x->z` não basta: o corpo pode mudar `x`, e a linguagem (§4.7, regra 1)
avalia o contêiner uma vez. O texto proposto é que um `array` que não é uma variável vá
para um ponteiro ao primeiro elemento (`i32 const *keel__c0 = x->z;`).

**Contorno.** Percorrer a vista: `foreach (i32 e, size_t i : x->z[..])`, com `keel.array`
importado.
