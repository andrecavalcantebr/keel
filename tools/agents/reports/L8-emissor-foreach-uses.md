<!--
   FILE: L8-emissor-foreach-uses.md
   DESC: L8: `foreach` e `uses` do emissor em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L8: `foreach` e `uses` do emissor em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L8` termina com `ALL OK`,
`sh test/cgen/bootstrap.sh` diz `41 modules, bootstrap/ is current`, e os dois `.c` do cartão não existem mais.
Nada foi commitado. Há três dúvidas de desenho que dependem do orquestrador (seção "Dúvidas e desvios"): a
principal é se `emit.common` pode receber as duas funções que também servem a módulos de L6/L7.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L8` (última execução, depois de todas as edições):

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L8
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
41 modules, bootstrap/ is current
```

Nomes antigos: `grep -rnwE` com os 20 `k_em_*` da tabela em `tools/cgen/src` e `test/cgen` (sem `bootstrap/`) não
acha nada. `uses.c` e `foreach.c` não existem mais em `tools/cgen/src/engine/emit/`. `test/cgen` não cita os dois
arquivos (nenhum `SRC=` apontava para eles), então não foi tocado.

Testes das áreas afetadas (`sh test/run.sh unit cli` e `sh test/run.sh parse diag gen`): `0 fail` em todas as
áreas. A `diag` imprime `67 failure cases; the catalog is covered 150/162`, que é a contagem informativa do
catálogo e não é falha.

## Tabela de nomes (antigo → módulo.nome → nome C)

Gerada das definições de `HEAD` (`9e8919c1`) antes de qualquer edição, com o `grep` das definições não `static`
de `uses.c` e `foreach.c`. Regra do cartão: `k_em_<x>` vira `<x>` no módulo, e o nome C é `emit_<módulo>_<x>`.
As linhas marcadas "chamada crua" são chamadas feitas por `shared.k` ao nome C, sem `import` (ver "Ciclos").

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_em_edits_foreach` | `emit.traversals.edits_foreach` | `emit_traversals_edits_foreach` |
| `k_em_traversal` | `emit.traversals.traversal` (chamada crua de `shared.k`) | `emit_traversals_traversal` |
| `k_em_handles_foreach` | `emit.traversals.handles_foreach` | `emit_traversals_handles_foreach` |
| `k_em_foreign_island` | `emit.uses.foreign_island` | `emit_uses_foreign_island` |
| `k_em_handles_use` | `emit.uses.handles_use` | `emit_uses_handles_use` |
| `k_em_handles_implicit_init` | `emit.uses.handles_implicit_init` | `emit_uses_handles_implicit_init` |
| `k_em_handles_ref` | `emit.uses.handles_ref` | `emit_uses_handles_ref` |
| `k_em_edits_uses` | `emit.uses.edits_uses` | `emit_uses_edits_uses` |
| `k_em_range_use` | `emit.uses.range_use` (chamada crua de `shared.k`) | `emit_uses_range_use` |
| `k_em_h_forward_decls` | `emit.uses.h_forward_decls` | `emit_uses_h_forward_decls` |
| `k_em_h_type_includes` | `emit.uses.h_type_includes` | `emit_uses_h_type_includes` |
| `k_em_use_includes` | `emit.uses.use_includes` | `emit_uses_use_includes` |
| `k_em_h_body_includes` | `emit.uses.h_body_includes` | `emit_uses_h_body_includes` |
| `k_em_type_h_includes` | `emit.uses.type_h_includes` | `emit_uses_type_h_includes` |
| `k_em_instance_type_includes` | `emit.uses.instance_type_includes` | `emit_uses_instance_type_includes` |
| `k_em_own_declaration` | `emit.common.own_declaration` (**movida**) | `emit_common_own_declaration` |
| `k_em_type_symbol` | `emit.common.type_symbol` (**movida**) | `emit_common_type_symbol` |
| `k_em_type_island_at` | `emit.common.type_island_at` (**movida**) | `emit_common_type_island_at` |
| `k_em_type_by_value` | `emit.common.type_by_value` (**movida**) | `emit_common_type_by_value` |
| `k_em_array_dim0` (wrapper de `array_dim0`) | **removido**: usa-se `emit.common.array_dim0` | — |
| `static array_dim0` | `emit.common.array_dim0` (`pub`, **movida**) | `emit_common_array_dim0` |
| `static detail_of` | `emit.common.detail_of` (`pub`, **movida**) | `emit_common_detail_of` |
| `static` restantes de `uses.c` (`span_end`, `qualifier_at`, `header_of_use`, `declared_here`, `own_protocol_call`, `marks_of3`, `call_args`, `own_call_rewritten`, `callee_module`, `returns_type_pointer`, `selection_mask`, `foreign_in`) | `priv` com o mesmo nome | — |
| `static` de `foreach.c` (`word`, `word_like`, `closing`, `is_statement_keyword`, `analyze`, `read_body`, `ptr_overloaded_of`, `written_name`, `analyze_call_over`, `trav_text`, `trav_type_is`, `trav_symbols`, `analyze_over`, `analyze_range_var`, `analyze_countable_var`, `island_at`, `put_uint`, `put_tok`, `put_s`, `take`, `array_value`, `container_value`, `body_brace_line`, `edits_over_array`, `edits_over`, `verb_symbol`, `names_module`, `walk_value`, `walk_brace_line`, `edits_walk`, `edits_range_var`, `edits_countable_var`, `fn_of`) | `priv` com o mesmo nome | — |

Nomes de identificadores locais e de tipos que o `cgen` recusa ou avisa (a regra do L4, "palavra do keel vira
outro nome e se registra"):

- `uses.k`: parâmetros e locais `type` → `tyk`, `dim` → `dmk`, `module` → `mod`; a `extent` local → `ext_decl`.
  (Strings como `"type:"` e `"dim:"` das marcas ficaram como estão: são texto da ilha.)
- `traversals.k`: local `type` de `analyze_over` → `tname`; campo `array` da struct `Over` → `arr_var`;
  typedef `Countable` → `CountableVar`. Os campos `type` de `Foreach`, `RangeVar` e `Countable` ficaram (campos
  não são construções, e o `cgen` não avisou).

## Grafo de dependência

Antes (C, por `#include`): `uses.c` chamava `parallels` (`parallel_interrupted`, `handles_parallel`), `use_paths`
(os `header_of*`, `add_include`, `raw_include`...), `generic`, `decls` (`skip`), `extents`
(`extent_column_uses`), `writer`, `mangle`, `shared` e `own_declaration`. `foreach.c` chamava `shared`, `mangle`,
`roles` (`name_overloaded`) e as três funções de `uses.c` (`type_island_at`, `type_by_value`, `array_dim0`).
`shared.k` chamava `k_em_range_use` (`uses`) e `k_em_traversal` (`foreach`). Os ciclos que existiam de verdade:

1. `shared` → `uses` → `shared`, e `shared` → `foreach` → `uses` → `shared`: `shared` chama `range_use` e
   `traversal`. Pelo cartão, quando `shared` chama uma função de `uses`/`foreach`, o protótipo fica em
   `emit_types.h` e não há `import`: `shared.k` chama `emit_uses_range_use` e `emit_traversals_traversal` pelo
   nome C (`shared.k:245` e `:302`), com os protótipos em `emit_types.h`.
2. `uses` → `parallels`, e `parallels` → `uses` (`k_em_type_symbol`, em `parallels.k:213`): resolvido movendo
   `type_symbol` para `emit.common` (abaixo). Pelo mesmo motivo, `matches` (`matches.k:332`) também usa
   `emit.common.type_symbol`.
3. `use_paths` → `uses` (`k_em_own_declaration`, em `use_paths.k:282`), e `uses` → `use_paths`: resolvido movendo
   `own_declaration` para `emit.common`.

Grafo final (cada linha é o `import` do `.k`; o `cgen` aceitou sem `circular-import`):

- `emit.common` → `shared`, `generic`, `mangle`.
- `emit.traversals` → `shared`, `mangle`, `roles`, `common`.
- `emit.uses` → `shared`, `generic`, `mangle`, `common`, `use_paths`, `parallels`, `decls`, `extents`, `writer`.
- `emit.shared` → `mangle`, `generic` (e chama `uses` e `traversals` pelo nome C, sem `import`).
- `emit.matches` e `emit.parallels` → `common` (novo), e os imports que já tinham.
- `emit.use_paths` → `common` (novo), e os imports que já tinham.
- `emit.supported` → `traversals` e `uses` (novos), e os que já tinha.

Ninguém importa `uses` ou `traversals`, exceto `supported`. `common` não importa nenhum módulo que importe `uses`
ou `traversals`.

## Funções movidas (de onde, para onde, linhas em `HEAD`)

- `detail_of` (`static`, `uses.c:29-50`) → `common.k` (`pub`). Ela precisa do `Detail` e do separador `→` (ver
  abaixo): o `ARROW` virou o literal `"\xE2\x86\x92"` dentro da função, para não deixar um `#define` vazar pelo
  facade (lição do L5).
- `Detail` (`typedef`, `uses.c:23-27`) → `emit_types.h`: é usado por `uses.k` e `common.k`, então pertence ao
  cabeçalho de tipos (regra do L6).
- `array_dim0` (`static`, `uses.c:311-367`) → `common.k` (`pub`). O wrapper `k_em_array_dim0` (`uses.c:369-371`)
  foi removido: era a mesma função com outro nome, e as duas chamadas (de `uses` e de `foreach`) passaram a
  `emit.common.array_dim0`.
- `own_declaration` (`uses.c:413-428`) → `common.k`.
- `type_symbol` (`uses.c:557-567`), `type_island_at` (`uses.c:569-580`), `type_by_value` (`uses.c:582-596`) →
  `common.k`.
- `ARROW` (`uses.c:21`): `#define` removido, ver `detail_of`.

## Renomeações de C que saem do porte

- Chamadas em `emit.c`, `files.c` e `instance.c`: os nomes `k_em_*` acima viraram os nomes C da tabela
  (`emit_uses_*`, `emit_traversals_*`, `emit_common_*`), por `\b` e lista exata.
- Os cabeçalhos gerados entram em `emit_internal.h`: `emit_common.h`, `emit_uses.h` e `emit_traversals.h`.
- `k_em_binder_arg`, `k_em_placed_header` e `k_em_unqualified` continuam em C (definidos em `instance.c` e
  `emit_types.h`); `uses.k` os chama pelo nome C antigo.

## O que mudou, arquivo por arquivo

- `engine/emit/uses.c` → `uses.k` (`git mv`; 946 → 806 linhas). `module emit.uses;`; os `#include` viraram
  `import_c` (`<string.h>`, `"engine/emit/emit_types.h"`, `"engine/names.h"`, `"engine/symtab.h"`) e os `import`
  dos módulos usados. Sem `#define ARROW`. `NO_TOKEN` continua (igual ao de `traversals.k` e aos outros `.k`).
  Os `static` viraram `priv`; as funções de `k_em_*` viraram `pub` com o nome da tabela. Os 17 blocos movidos
  saíram (ver acima).
- `engine/emit/foreach.c` → `traversals.k` (`git mv`; 968 → 974 linhas). `module emit.traversals;`, `import`
  de `shared`, `mangle`, `roles`, `common`; typedefs locais (`Foreach`, `Over`, `RangeVar`, `CountableVar`)
  ficaram no `.k`, por não serem usados por outro arquivo.
- `engine/emit/common.k` (novo; 151 linhas): `detail_of`, `array_dim0`, `own_declaration`, `type_symbol`,
  `type_island_at`, `type_by_value`. Todos `pub`.
- `engine/emit/emit_types.h`: saíram os protótipos das funções que viraram módulo, e entraram `Detail` e a
  declaração de `emit_uses_range_use` (com `KRangeUse`) e de `emit_traversals_traversal`, as duas que `shared.k`
  chama pelo nome C.
- `engine/emit/emit_internal.h`: `#include` de `emit_common.h`, `emit_uses.h` e `emit_traversals.h`.
- `engine/emit/shared.k`: duas chamadas cruas (`emit_uses_range_use`, `emit_traversals_traversal`). Nenhum
  `import` novo.
- `engine/emit/supported.k`: `import emit.traversals;`, `import emit.uses;`, e as chamadas `handles_*` e
  `foreign_island` qualificadas.
- `engine/emit/matches.k`, `parallels.k`: `import emit.common;` e `emit.common.type_symbol(...)` no lugar de
  `k_em_type_symbol`. (Fora da lista do cartão: só import e troca de chamada, regra das chamadas renomeadas.)
- `engine/emit/use_paths.k`: `import emit.common;` e `emit.common.own_declaration(...)`. (Mesmo caso.)
- `engine/emit/emit.c`, `files.c`, `instance.c`: chamadas renomeadas para os nomes C novos.
- Comentários de `tools/cgen/src` que citavam `uses.c` e `foreach.c` passaram a `uses.k` e `traversals.k`
  (em `elses.k`, `lines.k`, `routine.k`, `shared.k`, `supported.k`, `use_paths.k`, `emit.c`, `files.c`,
  `instance.c` e `emit_types.h`). O cabeçalho de `common.k` ainda diz "moved here from uses.c", de propósito.
- `engine/README.md`: não cita os dois arquivos, então não mudou.
- `tools/cgen/bootstrap/engine/emit/`: regenerado com `make -C tools/cgen bootstrap`. Novos `emit_common.*`,
  `emit_uses.*`, `emit_traversals.*`.
- `test/cgen/`: nada mudou.

## Dificuldades com o `cgen` ao compilar os `.k`

Ordem em que apareceram, com a mensagem como o `cgen` a deu.

1. **`implementation-limit` numa struct com um campo chamado `array`** (`traversals.k`, a `typedef` de `Over`).
   Mensagem: `traversals.k:118:1: error: the emitter does not cover this construction yet (at `typedef`)
   [implementation-limit]`. O que tentei: nada de início; eu já tinha o cabeçalho pronto. Depois, renomeei o
   campo `array` para `arr_var` (e o typedef `Countable` na mesma edição). O erro saiu. **Repro mínimo**,
   confirmado isolado (fora do repositório, `/tmp/keel-l8/repro/a/x/s.k`):
   ```
   module x.s;
   pub typedef struct { bool array; int n; } T;
   pub int h(int n) { return n; }
   ```
   `cgen --base-dir <repo>/base x/s.k` → `x/s.k:3:1: error: the emitter does not cover this construction yet (at `pub`) [implementation-limit]`.
   Com `bool arr_var;` (`x/u.k`) a emissão passa (o `ld` reclama só de `main`, que o repro não tem). `array` é palavra do keel (marcador de tipo); o campo com esse
   nome é o que o emissor recusa. Candidato a relatório em `achados/` (decisão do orquestrador).
2. **`keel-name-shadowed` numa variável local `extent`** (`uses.k:594:14`): `warning: `extent` is a keel word or the
   qualifier of an import: where it stands as a construction, keel still reads the construction [keel-name-shadowed]`.
   Tentei: ler a regra. Funcionou: renomear para `ext_decl` (zero avisos). Repro confirmado em
   `/tmp/keel-l8/repro/a/x/w.k` (`bool extent = ...;` dentro de uma função).
3. **`shadowed-injected-name` no typedef `Countable`** (`traversals.k:368:3`): `warning: `Countable` hides the type
   that `types` brought from `keel`: the bare name now means this declaration [shadowed-injected-name]`. Tentei: nada
   além da leitura. Funcionou: `CountableVar`. Não isolei repro, a mensagem é a do próprio `cgen`.
4. **Nada de `circular-import`.** O `cgen` aceitou o grafo final sem ciclo. Os três ciclos foram evitados pelo
   desenho (ver "Grafo"), e não por um erro do `cgen`.

Erros meus, não do `cgen` (registrados por honestidade): ao converter, meu `sed` que tirava o prefixo `k_em_`
pegou também três funções que continuam em C (`k_em_binder_arg`, `k_em_placed_header`, `k_em_unqualified`), e
gcc deu `implicit declaration`. Restaurei o prefixo. E a regra que renomeia `type` → `tyk` pulou as linhas que
começam com `*` (desreferência, `*type = 0;`), e o gcc deu `'type' undeclared`. Corrigi as duas linhas à mão.

## Dúvidas e desvios (para o orquestrador)

1. **`emit.common` também atende a L6/L7.** O cartão autoriza `common.k` para funções "que os dois módulos desta
   tarefa usam em comum". `type_symbol` é usada por `uses` e também por `matches` e `parallels` (L7). E
   `own_declaration` é usada por `uses` e também por `use_paths` (L6). Assim, `matches.k`, `parallels.k` e
   `use_paths.k` ganharam `import emit.common` e a troca de chamada. A alternativa, sem tocar esses três
   arquivos, é manter as duas em `uses.k` como `priv extern_c`, chamadas pelo nome C como `shared` chama
   `range_use`. Escolhi `common` porque `shared` já pede a forma sem `import`, e `common` evita um `extern_c` que
   não é keel. Confirme, ou mande a alternativa.
2. **Chamadas cruas de `shared.k`.** `shared.k` chama `emit_uses_range_use` e `emit_traversals_traversal` pelo
   nome C, sem `import`, como o cartão manda. Isso não é verificado pelo `cgen` (o nome não é de um módulo
   importado). A verificação é o `verify.sh` (o `make` linka, e o `behaviour identical` confere o resultado).
3. **Remoção do wrapper `k_em_array_dim0`** (`uses.c:369-371`): era uma função duplicada de `array_dim0`. Removi,
   porque o cartão pede que as funções "sem cópia privada" mantenham um só dono. Confirme se você prefere manter o
   nome antigo como alias.
4. **Renomeações de locais e do campo `array`**: não estavam no cartão. São as da seção "Tabela de nomes". O
   campo `array` foi renomeado por causa do repro 1; os locais, por causa dos avisos.
5. **`achados/`**: o repro 1 (campo `array` recusado) é candidato. Não criei a entrada, porque o fluxo de
   `achados/` é do orquestrador.

Nada foi commitado. Os arquivos fora da lista do cartão e tocados foram: `matches.k`, `parallels.k`,
`use_paths.k`, `supported.k` (imports e chamadas), e os comentários citados acima. Todos mudam só nomes e
imports; o `verify.sh` confere o comportamento.
