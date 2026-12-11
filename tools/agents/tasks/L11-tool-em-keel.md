<!--
   FILE: L11-tool-em-keel.md
   DESC: o `tool/` em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L11 — o `tool/` em keel (nível 1)

O que resta em C no `cgen` além de `main.c`, `build_info.c` e `memory.c`/`memory.h`. **Leia
antes**: os relatórios `tools/agents/reports/L1` a `L10` (sobretudo L9 e L10) e os cartões `L4` e
`L9` (cabeçalhos em fachada, nomes, API). O "retrato" é o `/tmp/keel-snap-L11`, já tirado. O
`Makefile` já trata a segunda raiz: um `.k` em `src/tool/` é um módulo de nome simples (a raiz é
`src/tool`), e o C gerado vai para `gen-k/tool/`; os módulos de `src/engine/` são importáveis
de lá (`import diag;`), e os cabeçalhos gerados são achados por `-I gen-k/engine -I gen-k/tool`.

## Objetivo

Portar, **sem mudar o comportamento**, um `.k` por `.c` (os nomes dos módulos são os dos arquivos,
exceto onde a tabela diz):

| `.c` hoje (`tool/`) | vira | módulo |
| :-- | :-- | :-- |
| `paths.c` (118) | `paths.k` | `paths` |
| `output.c` (75) | `output.k` | `output` |
| `report.c` (65) | `report.k` | `report` |
| `read_source.c` (58) | `read_source.k` | `read_source` |
| `roots.c` (36) | `roots.k` | `roots` |
| `base_resolve.c` (60) | `base_resolve.k` | `base_resolve` |
| `match_option.c` (33) | `match_option.k` | `match_option` |
| `instance_use.c` (157) | `instance_use.k` | `instance_use` |
| `run_cc.c` (232) | `run_cc.k` | `run_cc` |
| `stop_lex.c` (63) | `stop_lex.k` | `stop_lex` |
| `stop_parse.c` (51) | `stop_parse.k` | `stop_parse` |
| `stop_gen.c` (634) | `stop_gen.k` | `stop_gen` |
| `tool.c` (397) | `loading.k` | `loading` (o carregador de módulos; `tool` daria `tool.h`, que colide com o cabeçalho `tool/tool.h`) |

**Ficam em C**: `main.c` (o `main` não leva prefixo de módulo), `build_info.c` (recebe `-D` do
`Makefile`), `memory.c`, `memory.h` (um `static inline` de cabeçalho e dois contadores globais), e
os cabeçalhos de tipos (`args.h`, `cli_limits.h`).

## Nomes

- O nome C de uma função `pub` é `<módulo>_<nome>`. Nome keel da função = o antigo sem o prefixo
  `cgen_` **e sem a palavra do módulo repetida**: `cgen_path_normalize` em `paths` →
  `normalize` (C `paths_normalize`); `cgen_write_output` em `output` → `write` (C `output_write`);
  `cgen_stop_after_gen` em `stop_gen` → `run` (C `stop_gen_run`). Se o nome natural for palavra do
  keel (`write`? `main`? veja spec §2.2) ou colidir com uma `priv`, use outro e registre.
- **Tabela completa antes de editar** (antigo → módulo.nome → nome C), colada no começo do
  relatório; `sed` do nome mais longo ao mais curto, com `\b`.
- Funções do `tool/` com `void *tool` (o carregador opaco) ficam como estão na assinatura.
- Os estados de arquivo (`static` globais) ficam `static`.

## Cabeçalhos

`tool.h` → `tool_types.h` (`git mv`): os tipos (`CgenUnits`, `CgenInstanceUse`, as macros
`CGEN_SOURCES_CAP`, `CGEN_USE_CAP`) e os `#include`, sem os protótipos que viram módulo. Novo
`tool/tool.h`, fachada: inclui `tool_types.h` e os cabeçalhos gerados, **pelo nome que eles têm sob
`-I gen-k/tool`** (`#include "paths.h"`, `"output.h"`, `"loading.h"`...; o único nome que colidiria,
`tool.h`, foi evitado chamando o módulo de `tool.c` de `loading`). Se algum nome gerado colidir com
um cabeçalho do sistema ou do projeto, renomeie o módulo e registre. Em cada `.k`:
`import_c "tool/tool_types.h";`, **nunca** a fachada (ciclo de inclusão).

## Atualização (segunda tentativa)

Uma primeira tentativa parou numa decisão que agora está tomada; o trabalho dela está salvo em
`/tmp/l11/` (se a pasta ainda existir): `wip/tool/*.k` (13 módulos + `tool_types.h`),
`l11-wip.patch`, `conv.py`, `rename_in_fn.py`, e o relatório antigo em `tools/agents/reports/`.
Reaproveite, conferindo cada arquivo; a tabela de nomes daquele relatório vale.

- **`_POSIX_C_SOURCE`:** o `Makefile`, os testes e o `dist` já compilam com
  `-D_POSIX_C_SOURCE=200809L`. Os `.k` **não** devem ter `#define _POSIX_C_SOURCE` (num `.k` ele sai
  depois do `<stdint.h>` do prelúdio e não vale; é o achado G). Se algum `.c` ainda o define, deixe.
- `loading` exporta `diagnostics` (não `report`, que colide com `import report`).
- Ao remover `.c`, rode `make -C tools/cgen clean` antes do `verify`, senão sobram `.d` velhos.
- O Makefile, os testes e o `dist` já estão prontos para a raiz `src/tool`; não os edite.

## Testes

`test/cgen/unit/tool/*.sh` e `test/cgen/cli/*.sh`: os `SRC=` e as listas de arquivos que citam um
`.c` portado passam a citar `tools/cgen/gen-k/tool/<módulo>.c` (o nome do `.c` gerado de um módulo
sem ponto é o próprio nome). As chamadas renomeadas nos `*_main.c` de teste também.

## Arquivos

Pode criar, mover (`git mv`), editar e apagar só isto: os `.c` da tabela, `tool.h`
(→ `tool_types.h` + fachada), as chamadas renomeadas em `tools/cgen/src/**` e `test/cgen/**`,
`tools/cgen/src/engine/README.md` se citar os arquivos, `tools/cgen/bootstrap/` (só por `make
bootstrap`), o relatório. Não toque em normativos, `golden/`, `Makefile`, `.gitignore`; não faça
commit.

## Aceitação

`sh tools/agents/verify.sh compare /tmp/keel-snap-L11` termina com `ALL OK` (espere o verify
terminar); `sh test/cgen/bootstrap.sh` → `bootstrap/ is current`; só `main.c`, `build_info.c` e
`memory.c` restam em `src/tool/*.c`; nenhum nome antigo da tabela em `tools/cgen/src` e `test/cgen`.

## Relatório (`tools/agents/reports/L11-tool-em-keel.md`, em pt-BR)

A tabela de nomes, o grafo de dependência entre os módulos, cada dificuldade com o `cgen`
(mensagem, o que tentou, o que funcionou), cada ciclo e como se resolveu (sem cópia privada),
linhas de C antes e de `.k` depois. Se o `cgen` recusar uma forma que parecer bug, repro mínimo.
Se algo exigir decisão que o cartão não cobre, pare num estado verde e peça na mensagem final.
