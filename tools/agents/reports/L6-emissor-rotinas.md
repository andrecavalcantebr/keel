<!--
   FILE: L6-emissor-rotinas.md
   DESC: L6: papéis, rotinas, defer-escopo, constexpr, caminhos de uso e extent do emissor em keel
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L6: papéis, rotinas, defer-escopo, constexpr, caminhos de uso e extent do emissor em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L6` termina com `ALL OK`. Os seis `.c`
do cartão não existem mais, e `sh test/cgen/bootstrap.sh` diz `35 modules, bootstrap/ is current`. Nada foi commitado.

O cartão previa um ciclo que não cabia nas regras (`shared` ↔ `extents`, `shared` ↔ `constexpr_block`, `generic` →
`roles`/`extents`). O orquestrador aprovou mover as funções de baixo para `shared` (e `skip` para `decls`), sem cópia
privada. Essas mudanças estão nas seções "Funções movidas" e "Ciclos", com cada movimento registrado.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L6`:

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L6
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
35 modules, bootstrap/ is current
```

Nomes antigos: `grep -rnwE` com os nomes `k_em_*` dos seis módulos (e `emit_generic_skip`) em `tools/cgen/src` e
`test/cgen` não acha nada. `test/cgen/unit/emit/*.sh` não apontava para nenhum dos seis `.c`, então não mudou.

## Tabela de nomes (antigo → módulo.nome → nome C)

Regra do cartão: `k_em_<x>` vira `<x>` no módulo; o nome C é `emit_<módulo sem emit.>_<x>`.

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_em_word_like`, `k_em_same_text`, `k_em_close_square`, `k_em_fn_of`, `k_em_block_open`, `k_em_block_close`, `k_em_exit_target`, `k_em_at_fn_scope`, `k_em_goto_target`, `k_em_jump_target`, `k_em_lowered_exit` | `emit.defer_scope.<x>` (11) | `emit_defer_scope_<x>` |
| `k_em_edits_routine` | `emit.routine.edits_routine` | `emit_routine_edits_routine` |
| `k_em_header_of`, `k_em_header_of_module`, `k_em_header_of_instance`, `k_em_raw_include`, `k_em_add_include`, `k_em_own_type_path`, `k_em_import_rank`, `k_em_plain_arg`, `k_em_arg_header`, `k_em_own_instance`, `k_em_sym_is_tags_named` | `emit.use_paths.<x>` (11) | `emit_use_paths_<x>` |
| `k_em_param_count` | `emit.roles.param_count` | `emit_roles_param_count` |
| `k_em_name_overloaded`, `k_em_arity_suffix`, `k_em_nodiscard`, `k_em_edits_roles`, `k_em_edits_range_check` | `emit.roles.<x>` | `emit_roles_<x>` |
| `k_em_column_set`, `k_em_edits_column`, `k_em_edits_extent`, `k_em_extent_bodies`, `k_em_extent_column_uses`, `k_em_extent_protos`, `k_em_handles_column` | `emit.extents.<x>` | `emit_extents_<x>` |
| `k_em_is_extent` | `emit.shared.is_extent` (**movida**, ver abaixo) | `emit_shared_is_extent` |
| `k_em_edits_constblock`, `k_em_handles_constblock`, `k_em_pre_lines_constblock`, `k_em_post_lines_constblock`, `k_em_supported_constblock` | `emit.constexpr_block.<x>` | `emit_constexpr_block_<x>` |
| `k_em_constblock_rename` | `emit.shared.constblock_rename` (**movida**) | `emit_shared_constblock_rename` |
| `static param_count` (roles.c, nome interno) | `count_params` (priv) | — |
| `static` das seis unidades | `priv` com o mesmo nome | — |

Colisões de nome resolvidas: `roles.c` tinha `static size_t param_count` e a função pública `k_em_param_count`; a estática
virou `count_params` e a pública ficou com `param_count`. Em `use_paths.c` o parâmetro `module` virou `mod` (palavra do
keel). Em `routine.c` o parâmetro `modifier` virou `mod_name`, por aviso (dificuldade 1).

## Funções movidas (de onde, para onde, linhas)

Estes são os movimentos de função do cartão, com a linha de origem em `HEAD`. Cada um é dívida de projeto: o `shared`
cresceu e deve ser repensado no nível 2.

1. **`skip`**: de `engine/emit/generic.k` linhas 134-157, para o fim de `engine/emit/decls.k` (linhas 516-540). Motivo:
   `generic.skip` chamava `roles.param_count` e `extent.is_extent`, enquanto `roles` e `extents` importam `shared`, que
   importa `generic`. Em `decls` não há ciclo. Chamadas: `decls.k` usa `skip(e, n)` (local); `files.c`, `uses.c` usam
   `emit_decls_skip` (o `#define skip emit_decls_skip` de `files.c` foi atualizado).
2. **`is_extent` e os auxiliares**: de `engine/emit/extent.c` linhas 49-156 (`tok_is`, `ident`, `opens`, `closes`,
   `closer`, `blanks_after`, `k_em_extent_at` → `extent_at`, `k_em_is_extent` → `is_extent`), para o fim de
   `engine/emit/shared.k` (blocos `pub`, 6 auxiliares e 2 funções). Motivo: `shared.put_mangled` chamava `is_extent`, e
   `extents` importa `shared`. Os auxiliares ficaram públicos porque `extents.k` continua usando `tok_is`, `ident`,
   `opens`, `closes`, `closer` e `blanks_after` (agora `emit.shared.<x>`).
3. **Tipos e macros de `extent.c`**: `MAX_GROUPS`, `MAX_COLUMNS` e `typedef struct {...} Extent;` (linhas 28-29 e 31-47)
   foram para `engine/emit/emit_types.h`, porque `shared` e `extents` os usam. `NO_TOKEN` (identico nos `.k`) ficou em
   `extents.k` e em `shared.k`.
4. **Cadeia `cb_*` e `constblock_rename`**: de `engine/emit/constexpr_block.c` linhas 18-113 (`is_ident`, `body_of`,
   `cb_parts`, `cb_ordinal`, `cb_name`, `cb_use`) e linhas 282-288 (`k_em_constblock_rename` → `constblock_rename`), para o
   fim de `engine/emit/shared.k`. `put_range` (que chama `constblock_rename`) continua em `shared`. `cb_ordinal` ficou
   `priv`; os demais são `pub`, porque `constexpr_block.k` ainda os usa. Vieram junto o `typedef CbParts` (linhas 15-16,
   para `emit_types.h`) e `#define CB_NAME_MAX 200` (linha 13, para `shared.k`).
5. **Sem movimento para `put_range`/`put_mangled`**: ficaram em `shared`, como decidido.

Tamanho: `shared.k` foi de 334 para 552 linhas; `emit_types.h` de 379 para 357 (saíram 25 protótipos e entraram os tipos
de `extent.c` e `CbParts`); `generic.k` de 157 para 133; `decls.k` de 512 para 540.

## Ciclos (grafo final)

Depois dos movimentos, o `cgen` aceitou o grafo sem `circular-import`:

- `generic`: nenhum `import` de `emit.*`.
- `shared` → `generic`, `mangle`. Não importa mais `extents`, `constexpr_block`, `roles`.
- `roles`, `extents`, `constexpr_block`, `defer_scope`, `routine`, `use_paths` → `shared` (e `mangle`, `generic`,
  `writer` quando usados).
- `lines` → `shared`, `writer`, `constexpr_block`.
- `decls` → `lines`, `constexpr_block`, `roles`, `extents`, `arrays`, `generic`, `mangle`, `shared`, `writer`.
- `supported` → `decls`, `extents`, `constexpr_block`, e os demais construtos.
- Nenhum módulo importa `decls` ou `supported`, e nenhum importa `lines` exceto `decls` e `supported`.

## O que mudou, arquivo por arquivo

Seis `.c` movidos com `git mv` para `.k`: `defer_scope` (198→200 linhas), `routine` (216→218), `use_paths` (294→299),
`roles` (320→323), `extent.c` → `extents.k` (461→337, pois parte foi para `shared`), `constexpr_block` (288→184). Cada um
ganhou `module emit.<x>;`, `import` dos módulos keel usados, e `import_c "engine/emit/emit_types.h";`. Chamadas `emit_shared_*`
e similares viraram `emit.shared.*` etc. Os `static` viraram `priv`.

Arquivos de chamadas (renomeações C): `emit/emit.c`, `files.c`, `uses.c`, `instance.c`, `match.c`, `parallel.c`,
`foreach.c`, `defer.c`. `emit_types.h`: removeram-se os protótipos dos módulos novos, e entraram os tipos e o `CbParts`.
`emit_internal.h`: ganhou os `#include` dos 6 cabeçalhos gerados (`emit_defer_scope.h`, `emit_routine.h`,
`emit_use_paths.h`, `emit_roles.h`, `emit_extents.h`, `emit_constexpr_block.h`). `generic.k`, `decls.k`, `shared.k`,
`lines.k`, `supported.k`: imports e chamadas qualificadas. `tools/cgen/src/engine/README.md`: 1 linha (nome C do
`use_paths` e nome de arquivo). Comentários de `tools/cgen/src`: citações `*.c` dos seis arquivos viraram `*.k`.

`tools/cgen/bootstrap/`: regenerado com `make -C tools/cgen bootstrap` (rc 0). Os 6 módulos novos geraram
`emit_<x>.c/.h/.type.h`.

## Dificuldades com o `cgen` ao compilar os `.k`

Só o que o `cgen` disse (ou o C mostrou), na ordem em que apareceu.

1. **`keel-name-shadowed` (aviso)** em `routine.k:124:83` e `routine.k:200:16`:
   ``` warning: `modifier` is a keel word or the qualifier of an import ... [keel-name-shadowed] ```
   O que tentei: nada além de ler a regra. O que funcionou: renomear o parâmetro e a variável para `mod_name`; zero avisos.
2. **`keel-name-shadowed` (aviso)** em `extents.k:34:68`, três vezes:
   ``` warning: `type` is a keel word ... [keel-name-shadowed] ```
   O que funcionou: renomear o parâmetro de `extent_column_uses` para `ty`; zero avisos.
3. **Link quebrado depois de mudar um `.k`** (`emit_use_paths_raw_include`, `emit_use_paths_header_of`, `emit_decls_skip`):
   `make -C tools/cgen` terminou com `collect2: error: ld returned 1` e `referência não definida`. O objeto novo já existia
   (`nm` mostrava o símbolo). O que funcionou: rodar o `make` de novo, que linkou. Não entendi por que a primeira passada
   não linka; repro: alterar `use_paths.k` e rodar `make -C tools/cgen` (rc 2), depois de novo (rc 0). É uma dúvida, não
   um bug confirmado.
4. **Renomeação errada por `sed` (erro meu, não do `cgen`)**: a regra `k_em_X → emit_use_paths_X` foi aplicada também às
   definições dentro de `use_paths.k`, e o `cgen` gerou `emit_use_paths_emit_use_paths_header_of`, com `implicit
   declaration` nos `.c` chamadores. O que funcionou: desfazer o prefixo nas definições e nas chamadas internas do `.k`.
5. **`stage 0` no PATH**: com `PATH` apontando para `tools/cgen`, `cgen` falha com `base-not-found` (`tools/cgen/../lib/base`).
   O `Makefile` e o `bootstrap.sh` usam o `cgen` do sistema (`~/.local/bin/cgen`), e funcionam. Não é bug do `cgen`, mas
   fica registrado para quem for rodar o `bootstrap.sh` à mão.
6. **Sem avisos extras**: `#define NO_TOKEN` repetido em vários `.k` com o mesmo texto não gerou aviso. `module` como nome de
   campo (`k->module`, `ast->module`) não gerou aviso.

Renomeações feitas antes de o `cgen` reclamar, por precaução (não geraram aviso, então não houve falha): `module` →
`mod` em `use_paths.k`; `skip` local → `width` em `decls.k` (a variável `skip` colidiria com a função `skip` movida);
`param_count` estático → `count_params` em `roles.k`.

## Dúvidas e incoerências do cartão

1. **Ciclos fora do cartão**: o cartão não previa `skip`, `is_extent` e a cadeia `cb_*`. Apliquei a regra "mover a função
   de baixo" com aprovação do orquestrador. Não criei módulo novo, e não copiei nenhuma função.
2. **`shared` cresceu ~220 linhas**, com os auxiliares `tok_is`, `ident`, `opens`, `closes`, `closer`, `blanks_after`
   agora públicos (`emit.shared.<x>`). O nome `ident` é genérico e pode colidir no futuro. Sugestão para o nível 2:
   um módulo de reconhecimento de declarações (`extent`, `cb_*`) abaixo de `shared`.
3. **`put_range` e `put_mangled` continuam em `shared`**, e `shared` ainda importa `generic` e `mangle`. Se o nível 2 mover
   o reconhecimento, esses dois podem sair também.
4. **`tools/cgen/src/engine/README.md`**: além das linhas de nome, troquei citações de arquivos `.c` antigos. O cartão
   permitia isso só nas linhas das tabelas; as outras citações (comentários) foram atualizadas pelo mesmo critério.
5. **Notas de projeto em `emit_types.h` e `shared.k`**: os blocos novos carregam o rótulo `(L6)` no comentário, para
   que a origem fique rastreável.
