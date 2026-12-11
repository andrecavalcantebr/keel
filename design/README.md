<!--
   FILE: README.md
   DESC: Mapa dos documentos de `design/`
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# Mapa dos documentos de `design/`

Estado conferido em 2026-12-03, na branch `0.6.0`. Os quatro normativos na raiz
(`keel-spec.md`, `keel-rationale.md`, `keel-c-backend.md` e
`cgen-tool-spec.md`) definem o contrato. `design/` registra planos, decisões de
implementação e estudos datados; uma proposta antiga não altera o contrato.

| Documento | Como usar hoje |
| --- | --- |
| [cgen-defer-apos-baixa.md](cgen-defer-apos-baixa.md) | Estado do `defer` após `6a6a0b45` e caminho para a representação C posicionada exigida pelo backend §5.5.1. Documento de implementação, sem mudança normativa. |
| [cgen-em-keel.md](cgen-em-keel.md) | Plano de porte ainda em uso. Leia o estado do topo e o [ROADMAP §5](../ROADMAP.md#5-o-cgen-em-keel-050-a-100); as fases e datas originais não são um relatório de execução. |
| [cgen-em-keel-logbook.md](cgen-em-keel-logbook.md) | Diário de bordo do porte: caderno de atrito (uma linha por tropeço, na hora) e uma entrada por fase fechada, com métricas e lições. É o rascunho do relato de adoção da 1.0.0. |
| [cgen-tool.md](cgen-tool.md), [codegen-design.md](codegen-design.md), [parser-design.md](parser-design.md), [lexer-design.md](lexer-design.md), [diag-design.md](diag-design.md) | Desenhos que explicam decisões e invariantes do cgen em C. O inventário de arquivos, os marcos e as pendências originais são históricos; confira o código em `tools/cgen/src/` e os testes em `test/cgen/`. |
| [libs-spec.md](libs-spec.md) | Contrato próprio das bibliotecas, separado dos quatro normativos da linguagem. Verifique o estado de cada biblioteca no repositório `hull` antes de usar números e versões citados aqui. |
| [possibilidades.md](possibilidades.md) | Caderno de propostas, aceitas e descartadas em datas diferentes. Cada seção deve ser lida com o seu estado; o que entrou na linguagem está nos normativos e no `CHANGELOG.md`. |
| [analise-qualidade-codigo-compilador-01.md](analise-qualidade-codigo-compilador-01.md), [02](analise-qualidade-codigo-compilador-02.md), [analises.md](analises.md) | Fotografias de auditorias e análise. Achados posteriores estão em [`achados/`](../achados/README.md); confirme no código se uma observação ainda vale. |
| [mold-impacto.md](mold-impacto.md), [protocolo-impacto.md](protocolo-impacto.md), [proposta-implement-no-modulo.md](proposta-implement-no-modulo.md), [proposta-spec-papeis-protocolos-keel-code.md](proposta-spec-papeis-protocolos-keel-code.md), [requisitos-v0.md](requisitos-v0.md) | Estudos e propostas históricos; alguns foram recusados, outros substituídos. Não são tarefas abertas por si sós. |

## Cgen em C: mapa curto do código atual

- `tools/cgen/src/tool/` cuida da CLI, carga de arquivos, geração de saída,
  chamada ao `cc` e modos `--stop-after`. `tool.c` coordena; `stop_gen.c`
  produz os artefatos, e `run_cc.c` faz a compilação.
- `tools/cgen/src/engine/lexer/` reconhece tokens e diretivas em arquivos
  separados por classe de entrada. `engine/parser/` constrói declarações,
  símbolos, ilhas e fecho de instâncias; `parser_islands*` reparte as ilhas por
  função. `engine/diag.c` usa os catálogos gerados.
- `tools/cgen/src/engine/emit/` separa a montagem dos arquivos (`files.c`),
  escrita e linhas (`writer.c`, `lines.c`), nomes e usos (`mangle.c`, `uses.c`,
  `use_paths.c`) e as construções (`foreach.c`, `defer.c`, `match.c`, etc.).
  `KTraversal`, criado pelo parser, já entrega ao emissor a resolução de
  `foreach`/`walk` (commit `a6524910`).
- `test/run.sh AREA...` roda a fatia afetada durante o trabalho. Antes do
  push, `test/run.sh` sem argumentos executa a suíte completa; `golden/run.sh`
  é o oráculo de comportamento e dos dois perfis escritos à mão.

Este mapa é uma fotografia. Para o estado de trabalho, confira `git status -sb`,
`git log` e o [ROADMAP](../ROADMAP.md).
