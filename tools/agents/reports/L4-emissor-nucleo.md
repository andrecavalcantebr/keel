<!--
   FILE: L4-emissor-nucleo.md
   DESC: L4: o núcleo de texto do emissor em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L4: o núcleo de texto do emissor em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L4` termina com `ALL OK`, e
`sh test/cgen/bootstrap.sh` diz `bootstrap/ is current`. Há um desvio do cartão, que pede decisão do orquestrador
(a dupla de agregados, abaixo, "Desvios do cartão", item 1). Nada foi commitado.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L4`:

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L4
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
21 modules, bootstrap/ is current
```

Nomes antigos: `grep -rnwE` com os 72 nomes da tabela (com os nomes `k_writer_*`, `k_mangle_*`, `k_emit_raw` e
`k_emit_at` também) em `tools/cgen/src` e `test/cgen` não acha nada. Dois comentários de `engine/ast.k` que citavam
`k_em_declared_at` foram corrigidos à mão (o `sed` não cobria `.k`).

O `.snap` do cartão (`/tmp/keel-snap-L4`) existia de uma tentativa anterior; apaguei e refiz no `HEAD` limpo
(`79425c99`), antes de qualquer edição: 228 fontes.

## Tabela de nomes (antigo → módulo.nome → nome C)

Gerada a partir das definições não `static` de `HEAD` (72 nomes). Os nomes C seguem a regra de `mangle` (`emit_<módulo>_<nome>`).

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_writer_init` | `emit.writer.init` | `emit_writer_init` |
| `k_emit_raw` | `emit.writer.raw` | `emit_writer_raw` |
| `k_emit_at` | `emit.writer.at` | `emit_writer_at` |
| `k_writer_len` | `emit.writer.len` | `emit_writer_len` |
| `k_mangle_module` | `emit.mangle.module_name` | `emit_mangle_module_name` |
| `k_mangle_decl` | `emit.mangle.decl` | `emit_mangle_decl` |
| `k_mangle_path` | `emit.mangle.path` | `emit_mangle_path` |
| `k_mangle_instance_path` | `emit.mangle.instance_path` | `emit_mangle_instance_path` |
| `k_mangle_guard` | `emit.mangle.guard` | `emit_mangle_guard` |
| `k_mangle_entry` | `emit.mangle.entry` | `emit_mangle_entry` |
| `k_em_tok` | `emit.shared.tok` | `emit_shared_tok` |
| `k_em_tok_off` | `emit.shared.tok_off` | `emit_shared_tok_off` |
| `k_em_tok_end` | `emit.shared.tok_end` | `emit_shared_tok_end` |
| `k_em_first_tok_from` | `emit.shared.first_tok_from` | `emit_shared_first_tok_from` |
| `k_em_first_off` | `emit.shared.first_off` | `emit_shared_first_off` |
| `k_em_last_end` | `emit.shared.last_end` | `emit_shared_last_end` |
| `k_em_text_is` | `emit.shared.text_is` | `emit_shared_text_is` |
| `k_em_is_visibility` | `emit.shared.is_visibility` | `emit_shared_is_visibility` |
| `k_em_is_keel` | `emit.shared.is_keel` | `emit_shared_is_keel` |
| `k_em_line_start` | `emit.shared.line_start` | `emit_shared_line_start` |
| `k_em_line_end` | `emit.shared.line_end` | `emit_shared_line_end` |
| `k_em_line_at` | `emit.shared.line_at` | `emit_shared_line_at` |
| `k_em_limit` | `emit.shared.limit` | `emit_shared_limit` |
| `k_em_note_cap` | `emit.shared.note_cap` | `emit_shared_note_cap` |
| `k_em_take_cap` | `emit.shared.take_cap` | `emit_shared_take_cap` |
| `k_em_refuse` | `emit.shared.refuse` | `emit_shared_refuse` |
| `k_em_put_bytes` | `emit.shared.put_bytes` | `emit_shared_put_bytes` |
| `k_em_put_mangled` | `emit.shared.put_mangled` | `emit_shared_put_mangled` |
| `k_em_push_edit` | `emit.shared.push_edit` | `emit_shared_push_edit` |
| `k_em_push_in_line` | `emit.shared.push_in_line` | `emit_shared_push_in_line` |
| `k_em_drop_edits` | `emit.shared.drop_edits` | `emit_shared_drop_edits` |
| `k_em_declares_value` | `emit.shared.declares_value` | `emit_shared_declares_value` |
| `k_em_declared_at` | `emit.shared.declared_at` | `emit_shared_declared_at` |
| `k_em_named_island_at` | `emit.shared.named_island_at` | `emit_shared_named_island_at` |
| `k_em_sort_edits` | `emit.shared.sort_edits` | `emit_shared_sort_edits` |
| `k_em_scratch` | `emit.shared.scratch` | `emit_shared_scratch` |
| `k_em_put_source` | `emit.shared.put_source` | `emit_shared_put_source` |
| `k_em_continue_from` | `emit.shared.continue_from` | `emit_shared_continue_from` |
| `k_em_put_continued` | `emit.shared.put_continued` | `emit_shared_put_continued` |
| `k_em_put_range` | `emit.shared.put_range` | `emit_shared_put_range` |
| `k_em_nodes_from` | `emit.shared.nodes_from` | `emit_shared_nodes_from` |
| `k_em_node_past` | `emit.shared.node_past` | `emit_shared_node_past` |
| `k_em_overlaps` | `emit.shared.overlaps` | `emit_shared_overlaps` |
| `k_em_capture_ordinal` | `emit.shared.capture_ordinal` | `emit_shared_capture_ordinal` |
| `k_em_comment_edits` | `emit.lines.comment_edits` | `emit_lines_comment_edits` |
| `k_em_spanned_end` | `emit.lines.spanned_end` | `emit_lines_spanned_end` |
| `k_em_copy_edited` | `emit.lines.copy_edited` | `emit_lines_copy_edited` |
| `k_em_drop_nested` | `emit.lines.drop_nested` | `emit_lines_drop_nested` |
| `k_em_emit_line` | `emit.lines.emit_line` | `emit_lines_emit_line` |
| `k_em_emit_split` | `emit.lines.emit_split` | `emit_lines_emit_split` |
| `k_em_emit_opaque_range` | `emit.lines.emit_opaque_range` | `emit_lines_emit_opaque_range` |
| `k_em_emit_range` | `emit.lines.emit_range` | `emit_lines_emit_range` |
| `k_em_is_pub_inline` | `emit.decls.is_pub_inline` | `emit_decls_is_pub_inline` |
| `k_em_decl_edits` | `emit.decls.decl_edits` | `emit_decls_decl_edits` |
| `k_em_emit_import` | `emit.decls.emit_import` | `emit_decls_emit_import` |
| `k_em_emit_proto` | `emit.decls.emit_proto` | `emit_decls_emit_proto` |
| `k_em_aggregate_declarators` | `emit.shared.aggregate_declarators` (desvio) | `emit_shared_aggregate_declarators` |
| `k_em_put_aggregate_ref` | `emit.shared.put_aggregate_ref` (desvio) | `emit_shared_put_aggregate_ref` |
| `k_em_emit_extern` | `emit.decls.emit_extern` | `emit_decls_emit_extern` |
| `k_em_emit_constexpr_c11` | `emit.decls.emit_constexpr_c11` | `emit_decls_emit_constexpr_c11` |
| `k_em_extern_c_type_h` | `emit.decls.extern_c_type_h` | `emit_decls_extern_c_type_h` |
| `k_em_extern_c_priv` | `emit.decls.extern_c_priv` | `emit_decls_extern_c_priv` |
| `k_em_extern_c_lines` | `emit.decls.extern_c_lines` | `emit_decls_extern_c_lines` |
| `k_em_extern_c_inline` | `emit.decls.extern_c_inline` | `emit_decls_extern_c_inline` |
| `k_em_extern_c_text` | `emit.decls.extern_c_text` | `emit_decls_extern_c_text` |
| `k_em_handles_import_c` | `emit.decls.handles_import_c` | `emit_decls_handles_import_c` |
| `k_em_handles_type` | `emit.decls.handles_type` | `emit_decls_handles_type` |
| `k_em_handles_tags` | `emit.decls.handles_tags` | `emit_decls_handles_tags` |
| `k_em_handles_constexpr` | `emit.decls.handles_constexpr` | `emit_decls_handles_constexpr` |
| `k_em_handles_variable` | `emit.decls.handles_variable` | `emit_decls_handles_variable` |
| `k_em_handles_extern_c` | `emit.decls.handles_extern_c` | `emit_decls_handles_extern_c` |
| `k_em_handles_function` | `emit.decls.handles_function` | `emit_decls_handles_function` |

Nomes `static` que mudaram (não exportados, fora da tabela): `emit_line` (`lines.c`, colidia com o `pub emit_line`)
virou `write_line`; `k_em_has_static` (`decls.c`) virou `has_static`; `aggregate_edits` e `split_line` mantêm o nome.
As funções `static` viraram `priv`.

## Linhas antes e depois, por módulo

| Antigo (HEAD) | linhas | Novo | linhas |
| :-- | --: | :-- | --: |
| `writer.c` | 76 | `writer.k` (`emit.writer`) | 92 |
| `writer.h` | 52 | `writer.h` (só tipos e `#include`) | 31 |
| `mangle.c` | 103 | `mangle.k` (`emit.mangle`) | 125 |
| `mangle.h` | 48 | `mangle.h` (só `#include`) | 12 |
| `emit_core.c` | 310 | `shared.k` (`emit.shared`) | 333 (inclui os 2 agregados, ver desvio 1) |
| `lines.c` | 274 | `lines.k` (`emit.lines`) | 277 |
| `decls.c` | 507 | `decls.k` (`emit.decls`) | 491 |
| `emit_internal.h` | 465 | `emit_types.h` (tipos, macros, protótipos que continuam em C) | 404 |
| (novo) | | `emit_internal.h` (fachada: inclui `emit_types.h` e os cinco cabeçalhos gerados) | 15 |

## O que mudou, arquivo por arquivo

- `writer.c` → `writer.k` (`git mv`): `module emit.writer;`, `import_c "engine/emit/writer.h";`. `k_writer_init`,
  `k_emit_raw`, `k_emit_at`, `k_writer_len` viraram `pub` `init`, `raw`, `at`, `len`. As funções `put_*` são `priv`.
  O local `len` de `put_uint` virou `dn` (senão sombreia o `pub len`). A documentação das funções, que estava em
  `writer.h`, foi para o `.k` acima de cada `pub`.
- `writer.h`: ficou só com o `KWriter` e os `#include`; os protótipos saíram.
- `mangle.c` → `mangle.k` (`git mv`): `module emit.mangle;`. As seis funções viraram `pub` `module_name`, `decl`,
  `path`, `instance_path`, `guard`, `entry`. O parâmetro `module` virou `mod`, e o parâmetro `path` de `guard` virou
  `file` (ambos sombreariam os nomes do próprio módulo ou são palavras keel). A documentação foi para o `.k`.
- `mangle.h`: ficou só com os `#include` (sem tipos, o arquivo não tinha nenhum).
- `emit_core.c` → `shared.k` (`git mv`): `module emit.shared;`, 34 funções `pub` (`tok`, `tok_off`, `text_is`, `put_range`,
  `declared_at`, `scratch`...). O parâmetro `tok` de `refuse` virou `at_tok`; o de `capture_ordinal` também (ver
  dificuldade 2). Recebeu, do `decls.c`, os dois agregados (`aggregate_declarators`, `put_aggregate_ref`), ver desvio 1.
- `lines.c` → `lines.k` (`git mv`): `module emit.lines;`, 8 funções `pub`. `emit_line` (static) virou `write_line`.
  O parâmetro `type` de `aggregate_edits` virou `ty`. Importa `emit.shared` e `emit.writer`.
- `decls.c` → `decls.k` (`git mv`): `module emit.decls;`, 18 funções `pub`. Importa `emit.lines`, `emit.mangle`,
  `emit.shared` e `emit.writer`. Sem ciclo: `lines` não importa `decls`.
- `emit_internal.h` → `emit_types.h` (`git mv`): guarda `CGEN_ENGINE_EMIT_EMIT_TYPES_H`; saíram os 61 protótipos dos
  cinco módulos. Os comentários de documentação desses protótipos ficaram (os comentários do cabeçalho dizem
  `emit.lines (lines.k)`, `emit.decls (decls.k)` etc., e o das funções de `emit_core` foi para `emit.shared`).
  Os `.k` incluem `emit_types.h`, nunca a fachada (ciclo).
- `emit_internal.h` (novo): a fachada para os arquivos C da pasta. Quem incluía `emit_internal.h` continua incluindo.
- Chamadas renomeadas em 39 arquivos por `\b`, do nome mais longo para o mais curto: os arquivos de `emit/` (os
  construtores e `emit.c`, `files.c`, `instance.c`, `supported.c`, `roles.c` etc.), `tool/stop_gen.c`,
  `test/cgen/unit/emit/*_main.c`, `test/cgen/cli/*.sh` (só comentários) e `engine/README.md`.
- `tool/stop_gen.c`: `#include "engine/emit/mangle.h"` → `"engine/emit/emit_mangle.h"` (usa `emit_mangle_*`).
- `test/cgen/unit/emit/emit_writer_main.c` e `emit_mangle_main.c`: o `#include` passa a ser o cabeçalho gerado
  (`emit_writer.h`, `emit_mangle.h`).
- `test/cgen/unit/emit/emit_writer.sh` e `emit_mangle.sh`: `SRC=` aponta para `tools/cgen/gen-k/engine/emit/emit_writer.c`
  e `emit_mangle.c`. Os comentários dizem `writer.k` e `mangle.k`.
- `test/cgen/unit/tool/loader_regressions.py`: a lista de `.c` que a sonda linka ganhou `engine/emit/` (ver dificuldade 5).
- `engine/README.md`: duas linhas de prosa (`writer.c` → `writer.k`, `emit_core.c` → `shared.k`).
- `engine/ast.k`: dois comentários que citavam `k_em_declared_at` (`emit.shared.declared_at`).
- `tools/cgen/bootstrap/engine/emit/`: novo diretório, regenerado com `make -C tools/cgen bootstrap`.

## Desvios do cartão

1. **Os agregados foram para `emit.shared`, não `emit.decls`.** `aggregate_declarators` e `put_aggregate_ref` são
   chamados por `lines.k` (`aggregate_edits` e `emit_line`), e `decls.k` chama `lines.k`. Mantidos em `emit.decls`,
   criariam o ciclo `emit.lines` ↔ `emit.decls`. Repro do `cgen` (abaixo): ele recusa com `circular-import`. Os dois
   só usam `tok`, `is_visibility`, `text_is`, `put_bytes` e `put_mangled`, que já estão em `emit.shared`, então a mudança é
   mecânica. **Dúvida para o orquestrador:** confirmar o desvio ou mandar outra forma (por exemplo, `emit.lines` recebe os
   dois agregados por parâmetro). O desvio é o único ponto que não segue a tabela do cartão.
2. **Renomeações de `static` e de parâmetros, além da tabela:** `emit_line` (static) → `write_line`, para não colidir
   com `pub emit_line`; `k_em_has_static` → `has_static`; `module` → `mod` (`mangle.k`), `path` → `file` (`guard`),
   `len` → `dn` (`writer.k`), `tok` → `at_tok` (`refuse` e `capture_ordinal`), `type` → `ty` (3 funções). As
   quatro primeiras foram preventivas (seguem o que L1-L3 registraram) e não as testei na forma antiga; as duas últimas
   foram achadas pelo `cgen` (dificuldades 1 e 2).
3. **Documentação dos protótipos de `emit_internal.h`:** o cartão pedia a documentação dos protótipos de
   `writer.h`/`mangle.h` nos `.k`, e foi feito. Os comentários dos protótipos de `emit_internal.h` ficaram em
   `emit_types.h`, sem ser movidos, porque eram documentação do cabeçalho, não só do protótipo.
4. **Sonda `loader_regressions.py`:** o `emit.shared` gerado chama `k_em_traversal`, definido em `emit/foreach.c`.
   A sonda linkava só `engine/*.c`, `lexer`, `parser` e `gen-k`, e falhava com `ld`. Acrescentei `emit` à lista. É uma
   mudança em teste, fora da lista de chamadas do cartão, mas sem ela a suíte não passa.

## Dificuldades com o `cgen` ao compilar os `.k`

Só o que o `cgen` disse (ou o C mostrou pelo `#line`), na ordem em que apareceu.

1. **`keel-name-shadowed` (aviso) no parâmetro `type`.** Mensagem:
   ``` `type` is a keel word or the qualifier of an import: where it stands as a construction, keel still reads the construction [keel-name-shadowed] ```,
   em `shared.k:314:67`, `shared.k:327:53` e `lines.k:152:54`. O que tentei: nada além de ler a regra. O que funcionou:
   renomear o parâmetro para `ty` nas três funções; zero avisos, e a linha de base de avisos é zero.
2. **Sombreamento que o `cgen` não avisou (achado candidato).** O parâmetro `tok` de `capture_ordinal` tinha o nome da
   função `pub tok` do mesmo módulo. O `cgen` não deu diagnóstico; emitiu a chamada `tok(...)` crua no C, e o C
   recusou: `error: called object 'tok' is not a function` (em `shared.k:306-309`, pelo `#line`). Repro mínimo, fora do
   repositório (`/tmp/keel-l4-tools/repro/x/sh.k`):
   ```
   module x.sh;
   pub int tok(int a) { return a; }
   pub int f(int tok) { return tok(tok); }     // emitido: return tok(tok);   (C: erro)
   pub int g(int a) { return tok(a); }         // emitido: return x_sh_tok(a); (certo)
   ```
   O `cgen` aceita `f` sem aviso. A spec (§2.5) diz que verbo de módulo fica fora de `keel-name-shadowed`, então o
   aviso em si está de acordo; o problema é a chamada que sai crua quando há um local com o mesmo nome. Candidato a
   relatório de bug (`achados/`), para o orquestrador decidir. O que tentei: nada. O que funcionou: o parâmetro foi
   renomeado para `at_tok`.
3. **`circular-import` (não observado no porte).** Evitei pelo grafo de imports antes de compilar (desvio 1). Repro
   para confirmar que o `cgen` recusa o ciclo: `x/a.k` importa `x.b` e `x/b.k` importa `x.a`; saída:
   ``` x/b.k:2:1: error: module `x.a` is already being loaded: importing it here closes a cycle [circular-import] ```.
   O que funcionou: mover os dois agregados para `emit.shared`.
4. **`base-not-found` (ambiente, não bug).** Com um binário do `cgen` copiado para fora da árvore, o `make kgen` falha:
   ``` cgen: error: base directory not found (no keel.k under '/tmp/keel-l4-tools/../lib/base') [base-not-found] ```.
   O que funcionou: um diretório `s0/lib/base` apontando (symlink) para o `base/` do repositório, ao lado do binário.
5. **Erro de link da sonda (não é do `cgen`).** `ld: referência não definida para "k_em_traversal"` em
   `emit_shared_container_foreach_at`, ao rodar `loader_regressions.py`. O que tentei: nada além de achar a definição
   (`emit/foreach.c`). O que funcionou: incluir `engine/emit/*.c` na lista da sonda (desvio 4).
6. **Acertos sem aviso:** `priv` de função com `static`, `import_c <string.h>`, compostos literais `(Edit){ .kind = ... }`,
   `keel_buffer_KLexeme_ptr`, chamadas qualificadas `emit.mangle.decl(...)`, `emit.shared.tok(...)` e
   `import emit.X;` (sem avisos). Nenhum `role-missing` nesse porte: o `tok`, que devolve um `KToken` vindo do
   `ast`, não pediu `parent`.

Não houve troca de `#include` em C para quebrar ciclo: não foi preciso, porque o ciclo era só de keel (desvio 1).

## Stage 0 e como o `bootstrap` foi regenerado

`tools/cgen/Makefile` usa `STAGE0 ?= cgen`. O `cgen` no `PATH` é `/home/andre/.local/bin/cgen` (versão instalada), e o
`verify.sh` usa esse. Para gerar, usei uma cópia do binário do `HEAD` em `/tmp/keel-l4-tools/s0/bin/cgen`
(`make -C tools/cgen kgen STAGE0=...`, depois `make -C tools/cgen bootstrap STAGE0=...`). O `test/cgen/bootstrap.sh` regenera com o `cgen` do `PATH` e compara com o `bootstrap/`
(gerado pelo binário do `HEAD`): diz `bootstrap/ is current`, logo os dois geram o mesmo C.

## Dúvidas e incoerências do cartão

- Desvio 1 (agregados): a tabela do cartão e a regra de não-ciclo não cabem juntas; decidi pelo ciclo e registrei.
- O cartão diz que `emit_internal.h` vira `emit_types.h` e que a fachada inclui os cinco cabeçalhos gerados: feito. Mas
  o cartão não diz o que fazer com comentários que descrevem protótipos removidos; deixei-os no lugar (ver desvio 3).
- O cartão manda o `grep` das ocorrências antigas "comentários inclusive": feito. Não toquei em comentários de
  outros arquivos que citam `k_em_header_of` (`use_paths.c`), porque esse nome não está na tabela.

## Saída de `verify.sh` e de `bootstrap.sh` (última execução)

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L4
ALL OK
```

```
21 modules, bootstrap/ is current
```
