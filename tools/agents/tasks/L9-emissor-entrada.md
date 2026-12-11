<!--
   FILE: L9-emissor-entrada.md
   DESC: a entrada do emissor em keel: `emit`, `files` e `instance` (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L9 — a entrada do emissor em keel: `emit`, `files` e `instance` (nível 1)

Segue **exatamente** o `L4-emissor-nucleo.md` (nomes, cabeçalhos, passos, aceitação, relatório),
o `L5-emissor-construcoes.md` `L6-emissor-rotinas.md` `L7-emissor-defer-match-parallel.md` e `L8-emissor-foreach-uses.md` (ciclos,
macros/tipos locais, `emit.common`), com os relatórios `L4` a `L8` em `tools/agents/reports/`. Leia os dez antes. O "retrato" é o
`/tmp/keel-snap-L9`, já tirado.

## Arquivos portados (`engine/emit/`)

| Arquivo hoje | vira | módulo |
| :-- | :-- | :-- |
| `emit.c` (109) | `nodes.k` | `emit.nodes` |
| `files.c` (450) | `files.k` | `emit.files` |
| `instance.c` (911) | `instances.k` | `emit.instances` |

(`instances` evita a palavra do keel `instance`.) Depois desta tarefa **nenhum** `.c` resta em
`engine/emit/`.

## A API do emissor (`emit.h`)

`emit.h` é a interface que `tool/` usa (`k_emit_file`, `k_emit_instance`, `k_emit_instance_of`,
`k_emit_protocol_instance_of`, `k_emit_limit_text`, `k_emit_instance_redundant`,
`k_emit_generic_without_modifier`, `k_emit_module_is_generic`, `k_emit_protocol_function`).
Elas seguem a regra de nomes (módulo onde estão definidas: `k_emit_file` → `emit.files` função
`file` → C `emit_files_file`; `k_emit_instance_of` → `emit_instances_instance_of`...) e **as
chamadas em `tool/` e nos testes mudam**. `emit.h` se parte como os outros: os tipos
(`KEmitInstance`, `KEmitRefusal`, as `static inline`, as macros) vão para
`engine/emit/emit_api_types.h` (e `emit_types.h` passa a incluir esse, no lugar de `emit.h`);
o novo `emit.h` é a fachada, que inclui `emit_api_types.h` e os cabeçalhos gerados de
`emit.files` e `emit.instances`.

## Regras desta rodada

- Regra de nomes do L4: `k_em_<x>` do arquivo → função `<x>` do módulo (C `emit_defers_<x>`
  etc.); a tabela completa (antigo → módulo.nome → C) no começo do relatório, antes de editar.
- **Ciclos** (regra do L6, com uma licença nova): desenhe o grafo no relatório; mova a função de
  baixo para o módulo de que os dois dependem, **sem cópia privada**. Se o módulo de base
  (`emit.shared`) já estiver pesado, você **pode criar um módulo novo** (`emit.common`, em
  `emit/common.k`) para as funções que os três módulos desta tarefa usam em comum e
  que não pertencem a ninguém; registre cada função movida (de onde, para onde, linhas). Nunca
  mova para os módulos de L4/L5/L6 algo que eles passariam a importar de volta.
- `files.c` e `instance.c` chamam quase todo o resto do emissor: o grafo deles deve ficar no
  topo (nenhum módulo já portado os importa). Se um módulo já portado precisar chamar algo de
  `files`/`instances`, hoje o faz por nome C sem `import` (como `shared`); mantenha.
- Macros e tipos locais usados por mais de um arquivo: `emit_types.h`. Locais com palavra do
  keel (`module`, `dim`, `type`, `modifier`): renomeie.
- Dificuldade com o `cgen` que parece bug dele: repro mínimo no relatório.

## Aceitação e relatório

`sh tools/agents/verify.sh compare /tmp/keel-snap-L9` termina com `ALL OK`;
`sh test/cgen/bootstrap.sh` → `bootstrap/ is current`; nenhum nome antigo em `tools/cgen/src` e
`test/cgen`; os três `.c` não existem mais, e `ls tools/cgen/src/engine/emit/*.c` não acha nada. Relatório em
`tools/agents/reports/L9-emissor-entrada.md`, em pt-BR, como o do L4/L6.
Se algo exigir uma decisão que o cartão não cobre e não puder ser feito sem copiar função ou
sem mexer em arquivo fora do escopo, **pare** num estado que passa a aceitação e peça a decisão
na mensagem final (o orquestrador responde por mensagem e você continua).
