<!--
   FILE: U-papeis-no-corpo-do-generico.md
   DESC: achado U: o corpo de um genérico não é conferido contra os papéis
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# U. O corpo de um genérico não é conferido contra os papéis

**Situação:** aberto; depende de decisão. Já era assim na `45c7b598`.
**Origem:** conserto do P, 2026-12-26 (`coll.avl` e `coll.map`).

```keel
module gn type T;
import keel.arena as arena;
pub modifier gn byref { T *v; size_t n; };
pub inline bool init(child gn *g, parent arena.arena *a, size_t cap) {
    size_t m = arena.mark(a);
    T *v = arena.alloc(a, T, cap);
    arena.restore(a, m);
    v[0] = v[1];
    g->v = v; g->n = cap;
    return true;
}
```

`cgen --instance "gn.gn i32"` aceita. O mesmo corpo num módulo comum, com `i32` no lugar
de `T`, dá os dois erros que a spec manda (§4.12, regras 8 e 16): `role-missing` no
`arena.restore`, porque `a` não escreve `invalidates`, e
`child-region-after-invalidation` em `v[0]`.

**O que decidir.** A análise é lexical e não segue o fluxo do C (§4.12, casos especiais).
Conferir o genérico recusaria também este idioma, que a `coll` usa e que está certo:

```keel
if (!v) { arena.restore(a, m); return false; }
g->v = v;
```

As saídas são: conferir e mudar as bibliotecas; ou antes afrouxar a regra, para que a
invalidação num bloco que termina em `return` não alcance o que vem depois dele. A segunda
muda a spec e vale também para o módulo comum, que hoje recusa o idioma.
