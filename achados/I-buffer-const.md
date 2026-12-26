<!--
   FILE: I-buffer-const.md
   DESC: achado I, os verbos de leitura de keel.buffer e o contêiner const
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# I. Os verbos de leitura de `keel.buffer` não aceitam contêiner `const`

**Situação:** aberto; é escolha da base, e não bug do cgen.
**Origem:** porte do cgen, 2026-12-25. **Conferido:** `4c01207a`.

`length`, `get`, `ptr` e os outros verbos de leitura recebem `buffer *`. Quem chega
ao contêiner por um caminho `const` (`const KAst *a`, `a->tokens`) não os chama
sem perder o qualificador. `keel.arena` já escreve `const arena *a` em `mark`,
`length` e `capacity`.

Num programa do usuário, `s->b[0]` com `const S *s` traduz e o compilador C avisa:
`passing argument 1 of 'keel_buffer_i32_ptr1' discards 'const' qualifier`. Com
`-Werror`, não compila.

**Contorno.** O motor do cgen faz um cast na ponte `engine/storage_types.h`.

**A decidir.** Se os verbos que só leem passam a receber `const buffer *`
(`base/keel/buffer.k`). Muda a base e a emissão dela no golden.
