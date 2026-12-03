# Estado da branch 0.6.0 (2026-12-03)

- A 0.5.0 está publicada em `master` (tag `v0.5.0`). O trabalho corrente ocorre na
  branch de longa duração `0.6.0`; confirme com `git status -sb` antes de editar.
- Depois da limpeza e das correções de `matrix` registradas em
  [sessao-2026-11-30.md](sessao-2026-11-30.md), o commit `08ab2b85` corrigiu o
  tratamento do `...` variádico em `call_core`.
- O commit `a6524910` passou os dados resolvidos de `foreach` e `walk` do parser
  ao emissor em `KTraversal`, preservando o detalhe textual do dump. A suíte
  `test/run.sh` passou inteira: 110 verificações de geração, 200 do golden e
  45 de documentação, sem falhas.
- O próximo recorte da reestruturação, descrito em
  [tools/agents/passagem-2026-11-30.md](../../tools/agents/passagem-2026-11-30.md),
  é consolidar a identidade de nomes, tipos e instâncias usada por chamadas e
  includes. A passagem é histórica: seu item 1 (`foreach`/`walk`) já foi feito.

Não use esta nota como estado de trabalho sem conferir `git log` e `git status`.
