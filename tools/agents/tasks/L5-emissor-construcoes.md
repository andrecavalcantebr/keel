<!--
   FILE: L5-emissor-construcoes.md
   DESC: as construções simples do emissor em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L5 — as construções simples do emissor em keel (nível 1)

Segue **exatamente** o cartão `tools/agents/tasks/L4-emissor-nucleo.md` (regra de nomes,
cabeçalhos, passos, aceitação, relatório) e o relatório `tools/agents/reports/L4-emissor-nucleo.md`.
Leia os dois antes. Só mudam os arquivos, os módulos e o retrato.

## Arquivos portados (`engine/emit/`)

| Arquivo hoje | vira | módulo |
| :-- | :-- | :-- |
| `array.c` (275) | `arrays.k` | `emit.arrays` |
| `rangelit.c` (95) | `rangelit.k` | `emit.rangelit` |
| `else.c` (196) | `elses.k` | `emit.elses` |
| `index.c` (479) | `indexing.k` | `emit.indexing` |
| `subscript.c` (322) | `subscript.k` | `emit.subscript` |
| `core.c` (277) | `core.k` | `emit.core` |
| `generic.c` (173) | `generic.k` | `emit.generic` |
| `supported.c` (123) | `supported.k` | `emit.supported` |

(Os nomes `arrays`, `elses`, `indexing` evitam as palavras do keel `array`, `else`, `index`.)
Os outros `.c` de `emit/` **não** entram (`emit.c`, `files.c`, `instance.c`, `uses.c`,
`foreach.c`, `defer*.c`, `match.c`, `parallel.c`, `extent.c`, `roles.c`, `routine.c`,
`constexpr_block.c`, `use_paths.c`).

## Regra de nomes

Idêntica à do L4: cada função pública `k_em_<x>` do arquivo vira a função `<x>` do módulo (C:
`emit_<módulo sem emit.>_<x>`, por exemplo `emit_arrays_<x>`). Outros prefixos
(`k_emit_*` etc.) viram a função com o nome sem o prefixo, e a tabela completa
(antigo → módulo.nome → nome C) vai no início do relatório antes de qualquer edição. `static`
de função vira `priv`.

**Ciclos.** O `cgen` recusa `import` em ciclo (`circular-import`). Antes de converter, desenhe
no relatório o grafo de chamadas entre estes oito módulos e os cinco do L4
(`emit.writer`, `emit.mangle`, `emit.shared`, `emit.lines`, `emit.decls`); onde dois módulos se
chamam, mova a função que está embaixo para o módulo de que os dois dependem (como o L4 fez
com `aggregate_declarators`), e **registre cada movimento**. Funções que chamam um `.c` que
continua em C (não portado) não geram import: o protótipo vem de `emit_types.h`.

## Cabeçalhos

Como no L4: os protótipos dos módulos novos saem de `emit_types.h`, as `import_c` dos `.k` são
`engine/emit/emit_types.h` (nunca a fachada `emit_internal.h`), e `emit_internal.h` ganha os
`#include` dos oito cabeçalhos gerados. Os `SRC=` de `test/cgen/unit/emit/*.sh` que apontam para
um `.c` portado passam a apontar para o C gerado.

## Aceitação

`sh tools/agents/verify.sh compare /tmp/keel-snap-L5` termina com `ALL OK`;
`sh test/cgen/bootstrap.sh` → `bootstrap/ is current`; nenhum nome antigo em `tools/cgen/src`
e `test/cgen`; os oito `.c` não existem mais.

## Relatório

`tools/agents/reports/L5-emissor-construcoes.md`, em pt-BR, como o do L4.
