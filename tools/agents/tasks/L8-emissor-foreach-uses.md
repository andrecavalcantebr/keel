<!--
   FILE: L8-emissor-foreach-uses.md
   DESC: `foreach` e `uses` do emissor em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L8 — `foreach` e `uses` do emissor em keel (nível 1)

Segue **exatamente** o `L4-emissor-nucleo.md` (nomes, cabeçalhos, passos, aceitação, relatório),
o `L5-emissor-construcoes.md` `L6-emissor-rotinas.md` e `L7-emissor-defer-match-parallel.md` (ciclos, macros/tipos locais,
licença de `emit.common`), com os relatórios `L4` a `L7` em `tools/agents/reports/`. Leia os oito antes. O "retrato" é o
`/tmp/keel-snap-L8`, já tirado.

## Arquivos portados (`engine/emit/`)

| Arquivo hoje | vira | módulo |
| :-- | :-- | :-- |
| `foreach.c` (968) | `traversals.k` | `emit.traversals` |
| `uses.c` (946) | `uses.k` | `emit.uses` |

(`traversals` evita a palavra do keel `foreach`.) Os outros `.c` de `emit/` (`emit.c`, `files.c`,
`instance.c`) **não** entram.

## Regras desta rodada

- Regra de nomes do L4: `k_em_<x>` do arquivo → função `<x>` do módulo (C `emit_defers_<x>`
  etc.); a tabela completa (antigo → módulo.nome → C) no começo do relatório, antes de editar.
- **Ciclos** (regra do L6, com uma licença nova): desenhe o grafo no relatório; mova a função de
  baixo para o módulo de que os dois dependem, **sem cópia privada**. Se o módulo de base
  (`emit.shared`) já estiver pesado, você **pode criar um módulo novo** (`emit.common`, em
  `emit/common.k`) para as funções que os dois módulos desta tarefa usam em comum e
  que não pertencem a ninguém; registre cada função movida (de onde, para onde, linhas). Nunca
  mova para os módulos de L4/L5/L6 algo que eles passariam a importar de volta.
- `uses.c` é o maior consumidor das funções de `emit.shared`/`emit.generic`/`emit.use_paths`: o
  grafo dele é o que mais pode ter ciclo com os módulos já portados; desenhe-o primeiro. Se
  `emit.shared` ou `emit.decls` chamam `uses` ou `foreach` (hoje em C), o protótipo está em
  `emit_types.h`: não vira `import`.
- Macros e tipos locais usados por mais de um arquivo: `emit_types.h`. Locais com palavra do
  keel (`module`, `dim`, `type`, `modifier`): renomeie.
- Dificuldade com o `cgen` que parece bug dele: repro mínimo no relatório.

## Aceitação e relatório

`sh tools/agents/verify.sh compare /tmp/keel-snap-L8` termina com `ALL OK`;
`sh test/cgen/bootstrap.sh` → `bootstrap/ is current`; nenhum nome antigo em `tools/cgen/src` e
`test/cgen`; os dois `.c` não existem mais. Relatório em
`tools/agents/reports/L8-emissor-foreach-uses.md`, em pt-BR, como o do L4/L6.
Se algo exigir uma decisão que o cartão não cobre e não puder ser feito sem copiar função ou
sem mexer em arquivo fora do escopo, **pare** num estado que passa a aceitação e peça a decisão
na mensagem final (o orquestrador responde por mensagem e você continua).
