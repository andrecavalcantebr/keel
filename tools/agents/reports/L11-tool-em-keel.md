<!--
   FILE: L11-tool-em-keel.md
   DESC: L11: o `tool/` em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L11: o `tool/` em keel (nível 1): relatório

**Estado: concluído.** Os 13 módulos de `tools/cgen/src/tool/` viraram `.k`. Ficam em C só
`main.c`, `build_info.c` e `memory.c`, além dos cabeçalhos de tipos. Nada foi commitado.

Esta é a segunda tentativa. Reaproveitei o estado da primeira (`/tmp/l11/l11-wip.patch`, que aplicou
limpo sobre o `HEAD` 9e09f21b) e confirmei cada arquivo antes de usar. Não usei `/tmp/l11b/`
(`partial.patch` e `untracked.tar`): era de uma execução interrompida e não foi verificada.

## Aceitação

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L11
ALL OK
```

`sh test/cgen/bootstrap.sh`:

```
58 modules, bootstrap/ is current
```

`make -C tools/cgen clean` foi rodado antes do `verify`. `test/run.sh unit cli` também passou
(rc 0), antes e depois da última regeneração do bootstrap. Só `main.c`, `build_info.c` e `memory.c`
restam em `tools/cgen/src/tool/*.c`. Nenhum nome antigo da tabela aparece em `tools/cgen/src` nem em
`test/cgen`.

## Tabela de nomes (antigo → módulo.nome → nome C)

| Antigo | Keel | C gerado |
| :-- | :-- | :-- |
| `cgen_path_normalize` | `paths.normalize` | `paths_normalize` |
| `cgen_module_name_of` | `paths.module_name_of` | `paths_module_name_of` |
| `cgen_module_path` | `paths.module_path` | `paths_module_path` |
| `cgen_resolve_base_dir` | `base_resolve.dir` | `base_resolve_dir` |
| `cgen_match_long_option` | `match_option.named` | `match_option_named` |
| `cgen_instance_use_parse` | `instance_use.parse` | `instance_use_parse` |
| `cgen_output_force` | `output.force` | `output_force` |
| `cgen_write_output` | `output.write` | `output_write` |
| `cgen_read_source` | `read_source.read` | `read_source_read` |
| `cgen_report` | `report.show` | `report_show` |
| `cgen_source_under_root` | `roots.source_under_root` | `roots_source_under_root` |
| `cgen_source_in_multiple_roots` | `roots.source_in_several` | `roots_source_in_several` |
| `cgen_gen_depfile` | `run_cc.gen_depfile` | `run_cc_gen_depfile` |
| `cgen_run_cc` | `run_cc.run` | `run_cc_run` |
| `cgen_stop_after_lex` | `stop_lex.run` | `stop_lex_run` |
| `cgen_stop_after_parse` | `stop_parse.run` | `stop_parse_run` |
| `cgen_stop_after_gen` | `stop_gen.run` | `stop_gen_run` |
| `cgen_stop_after_instance` | `stop_gen.run_instance` | `stop_gen_run_instance` |
| `cgen_record_sources` | `stop_gen.record_sources` | `stop_gen_record_sources` |
| `cgen_loader_init` | `loading.init` | `loading_init` |
| `cgen_loader_for_generation` | `loading.for_generation` | `loading_for_generation` |
| `cgen_loader_size` | `loading.size` | `loading_size` |
| `cgen_loader_destroy` | `loading.destroy` | `loading_destroy` |
| `cgen_load` | `loading.load` | `loading_load` |
| `cgen_load_path` | `loading.load_path` | `loading_load_path` |
| `cgen_load_text` | `loading.load_text` | `loading_load_text` |
| `cgen_loader_report` | `loading.diagnostics` | `loading_diagnostics` |
| `cgen_loader_sources` | `loading.sources` | `loading_sources` |

Decisões de nome, todas de acordo com o cartão:

- `named` no lugar de `long`, que é palavra reservada do C.
- `diagnostics` no lugar de `report`, pela colisão com `import report` em `loading`.
- `read`, `show`, `run`, `dir`, `force`, `write`: o cgen aceitou todos; nenhum é palavra do keel.
  `read` e `run` ficaram porque o nome do módulo já diz o resto (`read_source.read`, `stop_lex.run`).

## Grafo de imports (sem ciclos)

- `paths`, `output`, `report`, `read_source`, `roots`, `base_resolve`, `match_option`, `run_cc`:
  nenhum import de outro módulo da ferramenta.
- `loading` → `paths`, `read_source`, `report`
- `instance_use` → `loading`
- `stop_lex` → `output`, `read_source`, `report`
- `stop_parse` → `loading`, `output`, `paths`
- `stop_gen` → `instance_use`, `loading`, `output`, `paths`, `report`

`loading` não importa nenhum `stop_*`, e nenhum módulo importa a fachada `tool.h`.

## Cabeçalhos

- `tool_types.h` (novo, untracked): os tipos `CgenUnits` e `CgenInstanceUse`, as macros
  `CGEN_SOURCES_CAP` e `CGEN_USE_CAP`, e os `#include` de `engine/ast.h`, `tool/memory.h` e
  `tool/args.h`. Os protótipos saíram. O cartão falava em `git mv`; como `tool.h` continua
  rastreado e modificado, o arquivo é novo, e o histórico fica como `M tool.h` mais `?? tool_types.h`.
- `tool.h` (modificado): fachada. Inclui `tool/tool_types.h` e os doze cabeçalhos gerados pelo nome
  que têm sob `-I gen-k/tool` (`paths.h`, `output.h`, ..., `loading.h`). Sem colisão.
- Cada `.k` importa `import_c "tool/tool_types.h";`, nunca a fachada.
- `args.h`: os protótipos de `cgen_match_long_option`, `cgen_source_under_root` e
  `cgen_source_in_multiple_roots` passaram para os nomes C novos.

## Tamanho

C antes (13 arquivos, `HEAD`): 1979 linhas (118 + 75 + 65 + 58 + 36 + 60 + 33 + 157 + 232 + 63 + 51 +
634 + 397). `.k` depois, mais `tool_types.h` (24): 1997 linhas (`paths` 119, `output` 75, `report` 66,
`read_source` 57, `roots` 37, `base_resolve` 59, `match_option` 34, `instance_use` 159, `run_cc` 232,
`stop_lex` 66, `stop_parse` 54, `stop_gen` 639, `loading` 400). O aumento vem de `import`/`import_c`,
`pub`/`priv` e as assinaturas.

## Dificuldades com o `cgen`

Nesta tentativa, o `cgen` não recusou nenhum dos 13 módulos. O build deu 0 avisos, com
`keel-name-shadowed` e `reserved-name` já resolvidos pelos renomes da primeira tentativa (ver
`/tmp/l11/report-antigo.md`, itens 1 a 3):

1. **`keel-name-shadowed` (resolvido com renome)**: `module` em `stop_parse` e `stop_gen`; `output` em
   `stop_lex`. Renomeados para `mod`, `kmod` e `dumped`, só no corpo da função.
2. **`reserved-name` (resolvido com renome)**: `keel_mod` colide com o C gerado em `stop_gen`.
   Renomeado para `prelude_mod` e `prelude_src`.
3. **`_POSIX_C_SOURCE` (não é mais bloqueio)**: a primeira tentativa parou aqui. O `Makefile` já tem
   `-D_POSIX_C_SOURCE=200809L`, e removi a linha `#define _POSIX_C_SOURCE` de todo `.k`. Nenhum `.k`
   tem a macro. `main.c` ainda a define, e o cartão manda deixar.
4. **Build com `.d` velho**: `make clean` antes do `verify`.

Não encontrei nenhuma mensagem do `cgen` que pareça bug, então não há repro a reportar.

## Testes ajustados

Os `SRC=` que citavam `tools/cgen/src/tool/<módulo>.c` passaram a citar
`tools/cgen/gen-k/tool/<módulo>.c`, com `loading.c` no lugar de `tool.c`. `memory.c` e `main.c`
continuam em `src/tool`. As chamadas renomeadas estão nos `*_main.c` e em `cli/*.sh`.

Duas mudanças de flag, que não são do cgen:

- `unit/tool/match_option.sh` e `unit/tool/roots.sh` agora compilam com
  `-D_POSIX_C_SOURCE=200809L` e com `-I` para `gen`, `gen-k`, `gen-k/engine` e `gen-k/tool`.
  Antes compilavam só o `.c` de C puro, e o `.c` gerado precisa de `keel.type.h`, que fica em `gen/`.
- `loader_regressions.py`: a lista de fontes passou a usar `gen-k/tool/{loading,paths,read_source,report}.c`
  e `src/tool/memory.c`.

## Pontos abertos

- **Comentários do engine citam os arquivos antigos**: `tools/cgen/src/engine/diag.k:2`,
  `engine/diag_types.h:2` (`tool/report.c prints`), `engine/ast.k:106` (`tool/stop_parse.c`). A
  `engine/README.md` foi corrigida (`tool/output.k`). Os comentários do engine não estavam na lista do
  cartão, então ficaram. Vale corrigir numa tarefa de prosa.
- **Prosa de testes**: cabeçalhos de `unit/tool/*.sh` e `*_main.c` ainda dizem `tool/paths.c`,
  `tool/output.c` etc. Só comentário; os testes rodam.
- **`dist/`** (ignorado pelo git) ainda tem a árvore antiga; sai na próxima `make dist`.
- **`tool/tool.c` como nome de módulo**: o cartão já previa `loading` no lugar de `tool`, e foi
  seguido. Nada a decidir.
- **Comentário de `output.k`**: a linha 2 do cabeçalho passa de 100 colunas. O cgen não recusa, e
  não corrigi para não mexer no que o verify já aprovou.
- O `bootstrap/tool/` é novo (untracked). É o que `make bootstrap` gera, e o cartão o pede.
