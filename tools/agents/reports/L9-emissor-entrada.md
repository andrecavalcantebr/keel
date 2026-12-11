<!--
   FILE: L9-emissor-entrada.md
   DESC: L9: a entrada do emissor em keel (`emit`, `files` e `instance`, nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L9: a entrada do emissor em keel (`emit`, `files` e `instance`, nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L9` termina com `ALL OK`;
`sh test/cgen/bootstrap.sh` diz `44 modules, bootstrap/ is current`; nenhum `.c` resta em `engine/emit/`; nenhum
nome antigo em `tools/cgen/src` e `test/cgen`. Nada foi commitado. Há três pontos que pedem decisão do orquestrador
(seção "Dúvidas e desvios"): a dependência mútua `files` ↔ `instances`, a forma da tabela de analisadores de
`nodes.k`, e dois achados do `cgen` (repros mínimos na seção de dificuldades).

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L9`:

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L9
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
44 modules, bootstrap/ is current
```

(A primeira execução de `verify.sh` falhou só em `make check`, na linha `bootstrap/ is stale`: o `bootstrap/` ainda era
o de antes da tarefa. Regenerado com `make -C tools/cgen bootstrap`, a segunda passou.)

Testes unitários do emissor, rodados direto: `test/cgen/unit/emit/emit.sh` (ok), `emit_writer.sh` (ok),
`emit_mangle.sh` (ok). `sh test/run.sh unit cli`: `exit=0`, nenhuma linha `FAIL`.

## Tabela de nomes (antigo → módulo.nome → nome C)

Gerada a partir de `HEAD` (`bb388c8b`) antes de qualquer edição, pela lista das funções não `static` de `emit.c`,
`files.c` e `instance.c`. Regra do cartão: `k_em_<x>` / `k_emit_<x>` vira `<x>` no módulo; o nome C é
`emit_<módulo>_<x>`. As que ganharam nome novo estão marcadas.

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_em_node_edits` (`emit.c`) | `emit.nodes.node_edits` | `emit_nodes_node_edits` |
| `k_emit_file` (`files.c`) | `emit.files.file` | `emit_files_file` |
| `k_emit_limit_text` (`files.c`) | `emit.files.limit_text` | `emit_files_limit_text` |
| `k_em_instance_h` (`files.c`) | `emit.files.instance_h` | `emit_files_instance_h` |
| `k_em_instance_c` (`files.c`) | `emit.files.instance_c` | `emit_files_instance_c` |
| `k_em_binder_arg` | `emit.instances.binder_arg` | `emit_instances_binder_arg` |
| `k_em_unqualified` | `emit.instances.unqualified` | `emit_instances_unqualified` |
| `k_em_rank_suffix` | `emit.instances.rank_suffix` | `emit_instances_rank_suffix` |
| `k_em_verb_on_modifier` | `emit.instances.verb_on_modifier` | `emit_instances_verb_on_modifier` |
| `k_em_unit_typedef` | `emit.instances.is_unit_typedef` (**nome mudado**: colidia com a `static unit_typedef` do mesmo arquivo) | `emit_instances_is_unit_typedef` |
| `k_em_unit_symbol` | `emit.instances.unit_symbol` | `emit_instances_unit_symbol` |
| `k_em_closure_file_symbol` | `emit.instances.closure_file_symbol` | `emit_instances_closure_file_symbol` |
| `k_em_binder_use` | `emit.instances.binder_use` (a macro `binder_use_in_fields` saiu) | `emit_instances_binder_use` |
| `k_emit_instance_of` | `emit.instances.instance_of` | `emit_instances_instance_of` |
| `k_emit_protocol_instance_of` | `emit.instances.protocol_instance_of` | `emit_instances_protocol_instance_of` |
| `k_em_places_instances` | `emit.instances.places_instances` | `emit_instances_places_instances` |
| `k_em_only_places` | `emit.instances.only_places` | `emit_instances_only_places` |
| `k_em_placed_supported` | `emit.instances.placed_supported` | `emit_instances_placed_supported` |
| `k_em_supported_placement` | `emit.instances.supported_placement` | `emit_instances_supported_placement` |
| `k_em_placed_header` | `emit.instances.placed_header` | `emit_instances_placed_header` |
| `k_em_placement_c` | `emit.instances.placement_c` | `emit_instances_placement_c` |
| `k_em_placement_bodies` | `emit.instances.placement_bodies` | `emit_instances_placement_bodies` |
| `k_emit_instance` (`instance.c`) | `emit.instances.instance_file` (**nome mudado**: `instance` é palavra do keel) | `emit_instances_instance_file` |
| `k_emit_instance_redundant` | `emit.instances.instance_redundant` | `emit_instances_instance_redundant` |
| `k_emit_generic_without_modifier` | `emit.instances.generic_without_modifier` | `emit_instances_generic_without_modifier` |
| `k_emit_module_is_generic` | `emit.instances.module_is_generic` | `emit_instances_module_is_generic` |
| `k_emit_protocol_function` | `emit.instances.protocol_function` | `emit_instances_protocol_function` |

Fora da tabela, por serem `static` (viram `priv`, com o nome da função) ou macros:

- `nodes.k`: `analyzer_is_idle` (priv), `run_analyzer` (priv, **novo**, ver "Desvios").
- `files.k`: `is_directive_opaque`, `type_h_body`, `header_function`, `header_body`, `h_body`, `type_h_has_content`,
  `h_has_content`, `raw`, `raw_slice`, `fit`, `emit_header`, `emit_c`, `main_takes_args`, `emit_entry`, `say_refusal`.
- `instances.k`: `same_text`, `same_slice`, `raw`, `raw_slice`, `put_slice`, `tags_count`, `binders`,
  `last_component`, `unit_typedef`, `put_token`, `put_gap`, `put_span`, `one_line`, `flush`, `emit_modifier`,
  `emit_typedef`, `emit_constexpr`, `is_static_assert`, `type_h_node`, `shares_earlier_span`, `is_function_with_body`,
  `emit_body`, `carried`, `has_modifier`, `instance_supported`, `arg_is_tag_ref`, `sibling_refs`, `emit_type_header`,
  `is_base`, `placed`.
- Macros: `EM_DASH` (em `files.k` e `instances.k`, como `#define` do `.k`); `skip` (`#define skip emit_decls_skip`,
  saiu: a chamada é `emit.decls.skip`); `binder_arg`, `rank_of`, `binder_use_in_fields` (aliases de `k_em_*`, saíram:
  a chamada é a função); `EMIT_CHECK_IDLE` (**novo**, em `emit_types.h`, ver "Desvios").
- `static inline` de `emit.h`, `k_emit_unit` e `k_emit_arg_file`: continuam em C (`emit_api_types.h`), com o nome.

## Grafo de dependências (imports)

Nos três módulos novos, cada linha é um `import` do `.k` (o `cgen` aceitou sem `circular-import`):

- `emit.nodes` → `arrays`, `decls`, `elses`, `routine`, `shared`, `uses`. Os 16 analisadores da tabela (ver
  "Desvios", item 2) são chamados **por nome C**, com protótipos em `emit_types.h`: o `cgen` só inclui o cabeçalho
  de um módulo importado que o arquivo de fato chama, e o da tabela não era incluído.
- `emit.files` → `decls`, `extents`, `generic`, `instances`, `lines`, `mangle`, `shared`, `supported`, `uses`, `writer`.
- `emit.instances` → `generic`, `lines`, `mangle`, `roles`, `shared`, `supported`, `use_paths`, `uses`, `writer`.
  **Não** importa `emit.files`: chama `emit_files_instance_h` e `emit_files_instance_c` por nome C (ver "Desvios", item 1).

Quem chama `emit.nodes`, `emit.files` ou `emit.instances` por nome C, sem `import` (sem ciclo, como `shared` faz com
`uses` no L8): `decls.k` e `lines.k` chamam `emit_nodes_node_edits`; `supported.k` chama
`emit_instances_places_instances`, `…placed_supported`, `…only_places`; `roles.k`, `shared.k`, `decls.k`, `uses.k`,
`use_paths.k` chamam `emit_instances_binder_arg`, `…unqualified`, `…unit_symbol`, `…closure_file_symbol`, etc. Todos
os protótipos estão em `emit_types.h`. Nenhum módulo já portado importa `nodes`, `files` ou `instances`.

## Linhas antes e depois

| Antigo (`HEAD`) | linhas | Novo | linhas |
| :-- | --: | :-- | --: |
| `emit.c` | 109 | `nodes.k` (`emit.nodes`) | 128 |
| `files.c` | 450 | `files.k` (`emit.files`) | 461 |
| `instance.c` | 911 | `instances.k` (`emit.instances`) | 917 |
| `emit.h` (tipos + protótipos) | 143 | `emit_api_types.h` (tipos, macros, `static inline`) | 103 |
| (idem) | | `emit.h` (fachada: inclui `emit_api_types.h`, `emit_files.h`, `emit_instances.h`, e a documentação das funções) | 47 |
| `emit_types.h` | 307 | `emit_types.h` (inclui `emit_api_types.h` no lugar de `emit.h`; `EMIT_CHECK_IDLE`; protótipos novos) | 331 |
| `emit_internal.h` | 36 | `emit_internal.h` (ganhou `emit_nodes.h`, `emit_files.h`, `emit_instances.h`) | 39 |

## O que mudou, arquivo por arquivo

- `emit.c` → `nodes.k` (`git mv`): `module emit.nodes;`. `k_em_node_edits` → `pub node_edits`. `analyzer_is_idle` é `priv`.
  A tabela `fn_analyzers` (16 ponteiros para funções) e o `enum N_ANALYZERS` viraram `run_analyzer(j, …)`, uma
  `switch` de 16 `case` na mesma ordem, e `#define N_ANALYZERS 16` (ver "Desvios", item 2). O bloco
  `#ifdef CGEN_CHECK_IDLE` virou `if (EMIT_CHECK_IDLE) { … }`, com `EMIT_CHECK_IDLE` definido em `emit_types.h`
  (mesmo comportamento: a checagem só roda numa build com `-DCGEN_CHECK_IDLE`).
- `files.c` → `files.k` (`git mv`): `module emit.files;`. `k_emit_file` → `pub file` (o parâmetro `module` virou
  `mod_name`, ver dificuldade 1); `k_emit_limit_text` → `pub limit_text`; `k_em_instance_h`/`k_em_instance_c` →
  `pub instance_h`/`instance_c`. `raw` e `raw_slice` foram movidos para o topo do arquivo, antes do primeiro uso
  (ver dificuldade 3). `#define skip emit_decls_skip` saiu: a chamada é `emit.decls.skip`.
- `instance.c` → `instances.k` (`git mv`): `module emit.instances;`. 22 funções `pub` (tabela acima), o resto `priv`.
  `#define binder_arg`, `rank_of`, `binder_use_in_fields` saíram (as chamadas são pelo nome da função). A
  declaração antecipada de `k_em_binder_arg` e de `k_em_binder_use` saiu (o `.k` não precisa). `modifier`, a
  variável local de `instance_supported`, virou `named` (ver dificuldade 1).
- `emit.h` → `emit_api_types.h` + `emit.h` (fachada). `emit_api_types.h` leva os tipos (`KEmitFile`, `KEmitRefusal`,
  `KEmitOptions`, `KEmitInstance`), as macros `K_EMIT_*` e as duas `static inline` (`k_emit_unit`,
  `k_emit_arg_file`). `emit.h` inclui `emit_api_types.h`, `emit_files.h` e `emit_instances.h` (gerados), e guarda a
  documentação de cada função da API; os protótipos saíram (vêm dos gerados).
- `emit_types.h`: inclui `emit_api_types.h` (antes incluía `emit.h`, o que seria ciclo com os gerados). Ganhou
  `EMIT_CHECK_IDLE` e os protótipos dos 16 analisadores (`emit_roles_edits_roles` … `emit_defers_edits_defer`), que
  `nodes.k` chama por nome C.
- `emit_internal.h`: inclui os três cabeçalhos gerados novos. Ninguém o inclui mais fora do diretório (os `.c` saíram).
- Chamadas renomeadas (por `\b`, do nome mais longo para o mais curto, com a tabela): `tools/cgen/src/tool/stop_gen.c`
  (`emit_files_file`, `emit_files_limit_text`, `emit_instances_instance_of`, `…protocol_instance_of`,
  `…instance_file`, `…instance_redundant`, `…module_is_generic`), `tools/cgen/src/tool/instance_use.c`
  (`emit_instances_generic_without_modifier`, `…protocol_function`, `…module_is_generic`),
  `test/cgen/unit/emit/emit_main.c` (`emit_files_file`, `emit_instances_instance_file`), e os `.k` já portados
  (`decls`, `lines`, `roles`, `shared`, `supported`, `use_paths`, `uses`): só nomes C, nenhuma troca de módulo.
- `test/cgen/unit/emit/emit.sh`: `SRC=` aponta para `tools/cgen/gen-k/engine/emit/emit_nodes.c` (era `emit.c`); o
  comentário do cabeçalho também. Os outros `.sh` do diretório não mudaram.
- `tools/cgen/bootstrap/`: regenerado (`make -C tools/cgen bootstrap`), com os três novos `emit_*.c/.h/.type.h`.
- Não tocados: normativos, `golden/`, `Makefile`, `.gitignore`, `engine/README.md` (a única linha de tabela sobre o
  emissor cita `emit/` como diretório, não os arquivos). Não há commit.

## Dificuldades com o `cgen` ao compilar os `.k`

Ordem em que apareceram (mensagem como o `cgen` deu; o que tentei; o que funcionou):

1. **`keel-name-shadowed` (aviso) e `reserved-name` (erro)**, em `make -C tools/cgen kgen`:
   - `instances.k:492:10: warning: `modifier` is a keel word or the qualifier of an import … [keel-name-shadowed]`. Local
     de `instance_supported`. Renomeado para `named` (3 linhas).
   - `files.k:419:50: warning: `module` is a keel word … [keel-name-shadowed]`. Parâmetro de `file`. Renomeado para
     `mod_name` (a assinatura e a atribuição de `e.module`; os chamadores são posicionais).
   - `files.k:138:14: warning: `extent` is a keel word …`. Local de `h_body`. Renomeado para `is_ext`.
   - `files.k:190:10: warning: `type_h` is a keel word …`. Local de `emit_header`. Renomeado para `type_file` (só a
     variável; as funções `type_h_body` etc. não mudaram).
   - `files.k:192:10: error: `keel_mod` is in the space of the generated C: names starting with `keel_` or `KEEL_` are
     reserved [reserved-name]`. Renomeado para `in_keel`. Erro sem repro extra: é a regra.
2. **`fn_analyzers undeclared` / `emit_roles_edits_roles undeclared` (erro do `gcc`, não do `cgen`)**, em `nodes.k`.
   Causas, em três camadas:
   - (a) a tabela de 16 ponteiros, `priv const Analyzer fn_analyzers[] = { emit_roles_edits_roles, … }`, o `cgen` aceita
     e prefixa o nome (`emit_nodes_fn_analyzers`, e também o `typedef Analyzer` vira `emit_nodes_Analyzer`), mas o
     `enum { N_ANALYZERS = sizeof fn_analyzers / … }`, que é texto cru, **não** é reescrito: `fn_analyzers` ficou
     indefinido no `gcc`. Tentei: `priv extern_c { typedef …; static const Analyzer fn_analyzers[] = …; enum … }`. O
     `cgen` recusou: `nodes.k:27:1: error: `static` does not apply to a type [static-on-type]` (o `priv extern_c`
     não aceita `typedef` dentro). Funcionou: trocar a tabela pela função `run_analyzer` com `switch` (mesma ordem; o
     `N_ANALYZERS` virou `#define`).
   - (b) os nomes C dos analisadores não estavam declarados no `.c` gerado: o `cgen` só inclui o cabeçalho de um
     módulo importado que o arquivo chama de fato (`import emit.roles;` sem chamada não gera `#include`). Funcionou:
     os 16 protótipos em `emit_types.h`, e os `import` sem uso foram tirados.
   - (c) o aviso `comparison of unsigned expression in '< 0' is always false` (gcc, `-Wtype-limits`) era consequência
     de (a); sumiu com o `switch`.
3. **`implicit declaration of function 'emit_files_raw'` e `static declaration … follows non-static` (erro do `gcc`)**,
   em `files.k`. Uma função `priv` chamada **antes** da definição no mesmo módulo: o `cgen` emite a chamada sem
   protótipo estático. **Repro mínimo** (fora do repositório, `/tmp/l9/repro/x/fwd.k`):
   ```
   module x.fwd;
   pub int f(int a) { return g(a) + 1; }
   priv int g(int a) { return a * 2; }
   ```
   `cgen --base-dir <repo>/base --stop-after=gen … x/fwd.k` → rc 0, sem aviso. O `x_fwd.c` gerado chama `x_fwd_g(a)`
   na linha 2 e define `static int x_fwd_g` na linha 3; `gcc -std=c11 -Wall -I. -c x/x_fwd.c` dá `error: static
   declaration of ‘x_fwd_g’ follows non-static declaration`. Não é o caso das `pub` (o cabeçalho gerado as declara).
   Funcionou: mover `raw` e `raw_slice` para antes do primeiro uso. **Candidato a relatório de bug** (`achados/`):
   ou o `cgen` emite o protótipo `static` das `priv` usadas antes, ou a ordem é exigida pela spec (decisão do
   orquestrador).
4. **Declaração opaca que nomeia um `priv` do módulo (candidato a lacuna da spec)**, repro (`/tmp/l9/repro/x/tab.k`):
   ```
   module x.tab;
   priv int tab[] = { 1, 2, 3 };
   enum { N_TAB = sizeof tab / sizeof tab[0] };
   pub int n(void) { return N_TAB; }
   ```
   `cgen` rc 0. A variável sai como `x_tab_tab` (`x_tab.c`), mas o `enum` vai ao `x_tab.type.h` **intacto**, com
   `sizeof tab`: `gcc -I. -c x/x_tab.c` dá `error: ‘tab’ undeclared here`. O conteúdo opaco de nível de arquivo não
   é renomeado, enquanto o `priv` é. Não corrigido aqui (não é o caso desta tarefa, e precisa de decisão de spec).
   Como o `nodes.k` não usa mais enum sobre a tabela, o porte não é afetado.
5. **Sem outras recusas.** `#define` de texto e de macro de função dentro do `.k` (`EM_STR2(x) #x`, `EM_DASH`), `static`
   de função virando `priv`, compostos literais `(Edit){ … }`, `Emit g = { .ast = …, … }`, `(keel_slice_char){ … }`,
   `import_c <string.h>;`, `sizeof`, `switch` sobre `unsigned j` e `emit.X.f(…)` sem aviso. `circular-import` não
   apareceu, porque o grafo foi desenhado antes (ver "Grafo").

## Desvios e decisões (para o orquestrador)

1. **`files` ↔ `instances`: uma das duas chamadas é por nome C.** `instances.k` chama `instance_h`/`instance_c` (que
   estão em `files.k`), e `files.k` chama `placement_c`, `placement_bodies`, `places_instances` e `only_places` (estão em
   `instances.k`). Os dois imports juntos dariam `circular-import`. Escolhi:
   `files.k` importa `instances`; `instances.k` chama `emit_files_instance_h`/`emit_files_instance_c` **por nome C**,
   com protótipos em `emit_types.h`. Alternativa: mover `instance_h`/`instance_c` (e `emit_header` com elas) para
   `instances.k`, o que deixaria `files.k` só com o `file` e o `limit_text`, mas `emit_header` é usado por
   `emit_c`/`emit_entry`/`instance_h`, e puxaria mais código. Confirme a escolha.
2. **Tabela de analisadores de `nodes.k` virou `switch`** (`run_analyzer`). Motivo: a forma `priv const … fn_analyzers[]`
   com nomes de função não funciona (dificuldade 2a), e a alternativa `priv extern_c` com `typedef` é recusada. O
   comportamento é o mesmo (mesma ordem de 0 a 15, mesmo corpo). Se preferir a tabela, precisa de um desenho do
   `cgen` para tabela de ponteiros; não é o caso de um porte mecânico.
3. **`EMIT_CHECK_IDLE` no lugar de `#ifdef`.** `.k` não tem `#if` de nível de função; a checagem fica compilada
   sempre e roda só com a macro. Behaviour: igual; a suíte com `-DCGEN_CHECK_IDLE` roda o mesmo código.
4. **Nomes que mudaram além da regra de sufixo:** `k_em_unit_typedef` → `is_unit_typedef` (a `static unit_typedef`
   do arquivo já tinha o nome); `k_emit_instance` → `instance_file` (`instance` é palavra do keel). Mudança de nome
   sem efeito no comportamento; confirme se prefere outro.
5. **`emit.h` se partiu como o cartão pede**, mas a documentação das funções da API ficou no `emit.h` (um bloco de
   comentários sem declaração), e não nos `.k`. Mover a documentação para cada `pub` é trabalho de texto; faço se for
   pedido.
6. **Comentários que citam `emit.c`, `files.c` e `instance.c`** (prosa de cerca de vinte `.k`, p. ex. `uses.k` "a regra
   de emit.c", `elses.k` "run after uses.k (emit.c)") e o cabeçalho de `emit_internal.h` ("for the C files of the
   directory") não foram trocados: são prosa, e a troca em lote é mecânica. Não afeta o comportamento.

## Aceitação extra

- `ls tools/cgen/src/engine/emit/*.c` → vazio (nenhum `.c` resta em `engine/emit/`).
- `grep -rnw` com os 27 nomes antigos de `k_em_*`/`k_emit_*` (os que saíram) em `tools/cgen/src` e `test/cgen`: vazio.
- `k_emit_unit` e `k_emit_arg_file` ficam (são `static inline` de cabeçalho, em C).
- `sh test/run.sh unit cli`: `exit=0`, sem `FAIL`.
