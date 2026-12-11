<!--
   FILE: AGENTS.md
   DESC: contexto para agentes
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: CC BY-SA 4.0
-->

# keel — contexto para agentes

keel é um parser de ilhas: ilhas de keel num mar de C. O `cgen` transpila `.k`
para C11/C23. O `README.md` apresenta o projeto.

Este arquivo é o contexto canônico de qualquer agente. O `CLAUDE.md` só aponta
para cá.

## Antes de começar

- **Gestão da memoria** No início de tarefas complexas ou novas sessões, consulte o MCP ai-memory buscando contexto relevante deste projeto. Ao concluir decisões de arquitetura, correções importantes ou padrões adotados, salve um resumo conciso no ai-memory.

- **A memória do projeto está em [`.claude/memory/`](.claude/memory/MEMORY.md).**
  Leia o `MEMORY.md` primeiro: é o índice curto das notas locais ainda úteis.
  O Git, os normativos e os documentos correntes do repositório prevalecem
  sobre a memória. Para histórico antigo, consulte o Git e o MCP ai-memory.

- **Estado (2026-11-29): a 0.5.0 está publicada** (tag `v0.5.0`, `master`). Não
  há pendência de normativo em aberto. O que mudou nos normativos, por versão,
  está no [`CHANGELOG.md`](CHANGELOG.md), e o que fica depois está no
  [`ROADMAP.md`](ROADMAP.md). Os achados das bibliotecas entram por
  [`achados/README.md`](achados/README.md). P16 (visibilidade do C que atravessa
  um módulo) foi resolvida em 2026-09-21, com o registro em
  `design/cgen-tool.md` §13.

- **Branches.** `master` é o que a última release prometeu: só recebe
  documentação não normativa que valha para a versão corrente e o merge da
  próxima release. O trabalho rotineiro vai na branch de longa duração da
  versão seguinte, hoje a `0.6.0` (ver o ROADMAP §5). Antes de commitar, `git status -sb`.

## Regras de trabalho

- **Discuta antes de editar os normativos** (`keel-spec.md`,
  `keel-rationale.md`, `keel-c-backend.md`, `cgen-tool-spec.md`): proponha o
  texto e o argumento, e só escreva depois do "sim" do André.
- **Os normativos são versionados (desde 2026-11-14).** Cada um traz a versão
  que descreve no cabeçalho. Toda alteração normativa leva a marca
  *(desde X.Y.Z)* na regra, no diagnóstico ou na opção que entrou ou mudou, com
  X.Y.Z a versão em que a mudança sai, e uma linha no `CHANGELOG.md`. O que
  existia na 0.1.2 não leva marca. Quando a versão sobe, o número muda no
  cabeçalho dos quatro documentos, no manual, no `main.c` e em
  `test/cgen/cli/args_partition.sh`.
- **Os achados das bibliotecas entram como relatório de bug**, e não como
  pedido de módulo (desde 2026-11-14): só valem se reproduzirem como bug do
  cgen ou lacuna da spec, com repro mínimo. O fluxo e o registro estão em
  [`achados/README.md`](achados/README.md). A linguagem está fechada, salvo
  bug ou erro de spec; a "stdlib" da v1 é só um conjunto de casos para depurá-la.
- **Cabeçalho em todo arquivo (regra do André, restabelecida em 2026-12-11).** Todo
  arquivo de código ou de documentação abre com este bloco; a data é mês abreviado em inglês
  e ano (`Dec, 2026`), o que vale para a data de criação do arquivo:

  ```c
  /*
     FILE: filename.ext
     DESC: simple description of this file
     AUTHOR: Andre Cavalcante with AI Partner
     DATE: Dec, 2026
     LICENSE: GPL v3
   */
  ```

  Nos `.md` o delimitador é `<!-- ... -->` (o comentário do markdown) e a licença é
  `LICENSE: CC BY-SA 4.0` (a documentação). Nos `.sh`/`.py`/`Makefile` use `#` por linha.
  Em código, a descrição e os comentários são em inglês; nos `.md`, a descrição e a prosa seguem em pt-BR. Exceções:
  arquivos cujo conteúdo é o oráculo (`golden/*/expected`, `test/**/expected*`) e arquivos
  gerados (`gen/`, `gen-k/`, `bootstrap/`), que não levam cabeçalho.
- **A prosa dos documentos é em pt-BR, e o código é em inglês**: nomes,
  comentários, ids de diagnóstico e mensagens do cgen, inclusive o código dentro
  dos documentos.
- **Os perfis c11 e c23 do golden são escritos à mão**, nunca derivados um do
  outro. "A emissão segue o `.k` sempre."
- `golden/run.sh` é o oráculo, e tem de ficar verde. Caso em construção leva
  `WIP` (ver `golden/README.md`).
- Trabalho local vai na branch da versão seguinte (hoje `0.6.0`, ver
  "Branches" acima), com um commit local depois de cada alteração. Durante o trabalho, `test/run.sh AREA...` roda só a
  fatia afetada (`unit cli lex parse diag gen golden golden:<caso> docs`; o
  cabeçalho do script diz o que rodar depois de mexer em quê). Os dois oráculos
  inteiros (`make -C tools/cgen check` e `golden/run.sh`, juntos em
  `test/run.sh` sem argumento) rodam antes de cada push, e o hook
  `.git/hooks/pre-push` os dispara. Os testes do cgen
  moram em `test/cgen/`, ao lado do `golden/`.

## Fluxo de trabalho (desde 2026-10-22)

- **O Opus ou Sonnet 5.5 orquestra:** lê, planeja, escreve os cartões de tarefa e os
  oráculos, revisa o diff de cada agente, integra e commita.
- **Os Haiku 5.5 implementam:** cada um recebe um cartão em
  `tools/agents/tasks/` e só reporta depois de passar a própria verificação
  (`tools/agents/verify.sh`). Como o Haiku é mais capaz que o modelo local de
  antes, o cartão pode delegar tarefas maiores (um arquivo inteiro, um
  refactor por partes, uma auditoria) e pedir mais verificações ao próprio
  agente.
- O modelo local (qwen, `tools/harness/`) não é mais usado: o harness foi
  retirado em 2026-10-22, e o que ele ensinou e continua valendo está na skill
  [`haiku-task`](.claude/skills/haiku-task/SKILL.md).
- Não se delega a decisão sobre normativo, nem o oráculo de uma tarefa de
  implementação: o oráculo é escrito à mão, nunca capturado da ferramenta.
- O detalhe está em [`tools/agents/README.md`](tools/agents/README.md).

## Protocolo de Continuidade (ai-memory)
- **Ao iniciar ou retomar trabalho:** Antes de alterar arquivos, consulte o `ai-memory` buscando pelas memórias mais recentes deste projeto (`tag: handoff` e o nome do repositório).
- **Checkpoints contínuos:** Não espere o fim da tarefa para salvar. A cada etapa concluída, arquivo alterado ou decisão tomada, atualize imediatamente uma memória com a tag `handoff` + `<nome-do-projeto>` contendo:
  1. Objetivo atual
  2. O que já foi feito e arquivos modificados
  3. Próximo passo exato e pendências
