<!--
   FILE: L6-emissor-rotinas.md
   DESC: papéis, rotinas, defer-escopo, constexpr, caminhos de uso e extent do emissor em keel
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L6 — papéis, rotinas, defer-escopo, constexpr, caminhos de uso e extent do emissor em keel (nível 1)

Segue **exatamente** o cartão `tools/agents/tasks/L4-emissor-nucleo.md` (regra de nomes,
cabeçalhos, passos, aceitação, relatório) e o `L5-emissor-construcoes.md` (ciclos), com os
relatórios `L4-...md` e `L5-...md` em `tools/agents/reports/`. Leia os quatro antes. Só mudam
os arquivos. "O retrato" que o cartão cita é o `/tmp/keel-snap-L6`, já tirado antes de qualquer
edição (o snapshot de comportamento de `verify.sh`); você não o refaz nem o altera.

## Arquivos portados (`engine/emit/`)

| Arquivo hoje | vira | módulo |
| :-- | :-- | :-- |
| `roles.c` (320) | `roles.k` | `emit.roles` |
| `routine.c` (216) | `routine.k` | `emit.routine` |
| `defer_scope.c` (198) | `defer_scope.k` | `emit.defer_scope` |
| `constexpr_block.c` (288) | `constexpr_block.k` | `emit.constexpr_block` |
| `use_paths.c` (294) | `use_paths.k` | `emit.use_paths` |
| `extent.c` (461) | `extents.k` | `emit.extents` |

(`extents` evita a palavra do keel `extent`.) Os demais `.c` de `emit/` **não** entram (`emit.c`,
`files.c`, `instance.c`, `uses.c`, `foreach.c`, `defer.c`, `match.c`, `parallel.c`).

## Regras que mudam em relação ao L4/L5, aprendidas nos dois

- **Ciclo de importação**: antes de converter, desenhe no relatório o grafo de chamadas entre
  estes seis módulos e os treze já portados (`emit.writer`, `mangle`, `shared`, `lines`, `decls`,
  `arrays`, `rangelit`, `elses`, `indexing`, `subscript`, `core`, `generic`, `supported`). Onde há
  ciclo, **mova a função que está embaixo** para o módulo de que os dois dependem. **Não faça
  cópia privada** de uma função para fugir do ciclo (o L5 fez com `tok`; é dívida): se a única
  saída for copiar, pare, deixe a função em C num `priv extern_c` ou no módulo mais baixo e
  registre.
- **Macros e tipos locais** (`#define`, `typedef` que outro módulo ou `.c` também usa) vão para
  `emit_types.h`, não para o `.k`: o que fica num `.k` vaza pelo cabeçalho gerado.
  Renomeie uma macro cujo nome já exista em outro lugar.
- Palavra reservada ou sombreada (`module`, `dim`, `keel_*`): renomeie o local, registre.
- Ao achar um comportamento do `cgen` que parece bug, escreva o repro mínimo no relatório.

## Aceitação e relatório

`sh tools/agents/verify.sh compare /tmp/keel-snap-L6` termina com `ALL OK`;
`sh test/cgen/bootstrap.sh` → `bootstrap/ is current`; nenhum nome antigo em `tools/cgen/src` e
`test/cgen`; os seis `.c` não existem mais. Relatório em
`tools/agents/reports/L6-emissor-rotinas.md`, em pt-BR, como o do L4 (tabela de nomes no começo,
grafo de dependência, cada dificuldade com o `cgen`, cada decisão sobre ciclo).
