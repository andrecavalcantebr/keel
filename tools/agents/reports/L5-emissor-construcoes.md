<!--
   FILE: L5-emissor-construcoes.md
   DESC: L5: as construções simples do emissor em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L5: as construções simples do emissor em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L5` termina com `ALL OK`, e
`sh test/cgen/bootstrap.sh` diz `bootstrap/ is current`. Há desvios do cartão, todos no relatório (seção "Desvios e
movimentos"), e dúvidas para o orquestrador (seção "Dúvidas"). Nada foi commitado.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L5` (última execução, depois do último `make -C tools/cgen bootstrap`):

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L5
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
29 modules, bootstrap/ is current
```

O `.snap` (`/tmp/keel-snap-L5`) foi refeito no `HEAD` limpo (`fc962ce6`), antes de qualquer edição: 228 fontes. Um
`/tmp/keel-snap-L5` de antes existia; apaguei com `rm -rf` e refiz.

Nomes antigos: `grep -rnwE` com os 25 nomes da tabela (incluindo `k_em_uses_share`) em `tools/cgen/src` e `test/cgen` não acha
nada. Os oito `.c` não existem mais. `test/cgen` não teve nenhuma alteração (nenhum teste apontava para os `.c` portados).

## Tabela de nomes (antigo → módulo.nome → nome C)

Gerada das definições não `static` dos oito `.c` em `HEAD` (`fc962ce6`): 25 funções. Regra do cartão (L4): o prefixo
`k_em_` sai e o nome C é `emit_<módulo>_<nome>`. A única linha fora da regra está marcada (desvio 1).

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_em_edits_array` | `emit.arrays.edits_array` | `emit_arrays_edits_array` |
| `k_em_edits_struct_arrays` | `emit.arrays.edits_struct_arrays` | `emit_arrays_edits_struct_arrays` |
| `k_em_supported_struct_arrays` | `emit.arrays.supported_struct_arrays` | `emit_arrays_supported_struct_arrays` |
| `k_em_handles_array` | `emit.arrays.handles_array` | `emit_arrays_handles_array` |
| `k_em_edits_rangelit` | `emit.rangelit.edits_rangelit` | `emit_rangelit_edits_rangelit` |
| `k_em_handles_else` | `emit.elses.handles_else` | `emit_elses_handles_else` |
| `k_em_edits_else` | `emit.elses.edits_else` | `emit_elses_edits_else` |
| `k_em_edits_else_tail` | `emit.elses.edits_else_tail` | `emit_elses_edits_else_tail` |
| `k_em_edits_index` | `emit.indexing.edits_index` | `emit_indexing_edits_index` |
| `k_em_handles_index` | `emit.indexing.handles_index` | `emit_indexing_handles_index` |
| `k_em_constexpr_value` | `emit.indexing.constexpr_value` | `emit_indexing_constexpr_value` |
| `k_em_array_of` | `emit.indexing.array_of` | `emit_indexing_array_of` |
| `k_em_array_dim` | `emit.indexing.array_dim` | `emit_indexing_array_dim` |
| `k_em_handles_subscript` | `emit.subscript.handles_subscript` | `emit_subscript_handles_subscript` |
| `k_em_edits_subscript` | `emit.subscript.edits_subscript` | `emit_subscript_edits_subscript` |
| `k_em_handles_core` | `emit.core.handles_core` | `emit_core_handles_core` |
| `k_em_edits_core` | `emit.core.edits_core` | `emit_core_edits_core` |
| `k_em_module_is_generic` | `emit.generic.module_is_generic` | `emit_generic_module_is_generic` |
| `k_em_over_protocol` | `emit.generic.over_protocol` | `emit_generic_over_protocol` |
| `k_em_generic_out` | `emit.generic.generic_out` | `emit_generic_generic_out` |
| `k_em_other_modifier` | `emit.generic.other_modifier` | `emit_generic_other_modifier` |
| `k_em_skip` | `emit.generic.skip` | `emit_generic_skip` |
| `k_em_uses_share` | `emit.decls.uses_share` (**movida para `decls.k`**, desvio 1) | `emit_decls_uses_share` |
| `k_em_supported_declaration` | `emit.supported.supported_declaration` | `emit_supported_supported_declaration` |
| `k_em_supported` | `emit.supported.supported` | `emit_supported_supported` |

Nomes `static` que mudaram (não exportados, fora da tabela): `constexpr_value` (static de `index.c`) virou
`constexpr_of`, porque colidia com o `pub constexpr_value` (dificuldade 3). Todas as outras `static` viraram `priv` com o
mesmo nome. Os locais `module` e `dim` de `core.c` viraram `in_module` e `is_dim_verb` (dificuldade 2).

## Grafo de imports (antes de converter, e depois)

Antes de converter, o grafo tinha um ciclo que o cartão não previa: `emit.shared.put_mangled` chama
`k_em_generic_out` (o `put_mangled` precisa de `generic_out` para decidir o nome de um tipo de extent de módulo genérico),
e `emit.generic` precisava de `emit.shared` (`tok`, `declared_at`). Ver desvio 1.

Depois da conversão (todas as arestas são `import` de `.k`; nenhuma é ciclo):

- `emit.generic`: nenhuma importação de `emit.*` (só `import_c` de `names.h`, `symtab.h`, `emit_types.h`).
- `emit.shared` → `emit.mangle`, `emit.generic`
- `emit.arrays`, `emit.rangelit`, `emit.elses`, `emit.indexing` → `emit.shared`
- `emit.subscript`, `emit.core` → `emit.shared`, `emit.indexing`
- `emit.lines` → `emit.shared`, `emit.writer` (inalterado do L4)
- `emit.decls` → `emit.lines`, `emit.mangle`, `emit.shared`, `emit.writer`, `emit.arrays`, `emit.generic`
- `emit.supported` → `emit.shared`, `emit.decls`, `emit.arrays`, `emit.elses`, `emit.indexing`, `emit.subscript`,
  `emit.core`, `emit.generic`
- os `.c` que continuam em C (`extent.c`, `match.c`, `parallel.c`, `defer.c`, `foreach.c`, `roles.c`, `routine.c`,
  `emit.c`, `files.c`, `instance.c`, `uses.c`...) chamam os oito pelo facade `emit_internal.h`, sem import.

## Linhas antes e depois, por módulo

| Antigo (HEAD) | linhas | Novo | linhas |
| :-- | --: | :-- | --: |
| `array.c` | 275 | `arrays.k` (`emit.arrays`) | 277 |
| `rangelit.c` | 95 | `rangelit.k` (`emit.rangelit`) | 97 |
| `else.c` | 196 | `elses.k` (`emit.elses`) | 198 |
| `index.c` | 479 | `indexing.k` (`emit.indexing`) | 482 |
| `subscript.c` | 322 | `subscript.k` (`emit.subscript`) | 325 |
| `core.c` | 277 | `core.k` (`emit.core`) | 280 |
| `generic.c` | 173 | `generic.k` (`emit.generic`) | 157 (sem `uses_share`, que foi para `decls.k`; com a cópia de `tok`) |
| `supported.c` | 123 | `supported.k` (`emit.supported`) | 132 |
| `decls.k` (L4) | 491 | `decls.k` (+ `uses_share` e 2 imports) | 512 |
| `shared.k` (L4) | 333 | `shared.k` (+ 1 import e o `emit.generic.generic_out`) | 334 |
| `emit_types.h` | 404 | `emit_types.h` (sem os 25 protótipos movidos) | 379 |
| `emit_internal.h` (L4) | 15 | `emit_internal.h` (+ 8 `#include`s gerados) | 24 |

## O que mudou, arquivo por arquivo

- `git mv` dos oito `.c` para `.k`, com `module emit.<x>;` depois do comentário de cabeçalho. Os `#include` viraram
  `import_c <string.h>;`, `import_c "engine/names.h";`, `import_c "engine/symtab.h";` e, no fim, `import_c
  "engine/emit/emit_types.h";` (nunca a fachada). Os `import emit.X;` são os módulos realmente usados.
- `static` de função viraram `priv`. As chamadas aos cinco módulos do L4 viraram qualificadas (`emit.shared.tok(...)`,
  `emit.decls.emit_import` etc.); as chamadas dentro do mesmo módulo ficaram sem qualificador; as chamadas a `.c` que
  continuam em C ficaram com o nome C antigo (`k_em_is_extent`, `k_em_param_count`...).
- `generic.k`: as duas declarações-protótipo e os `#define over_protocol` e `#define skip` foram removidos (keel não tem
  protótipo nem alias de macro para funções); o `skip` usado em `uses_share` virou `emit.generic.skip`.
- `decls.k`: recebeu `uses_share` no fim (`pub bool uses_share`), e os imports `emit.arrays` e `emit.generic`. A chamada
  `k_em_generic_out` virou `emit.generic.generic_out`; `k_em_supported_struct_arrays` virou
  `emit.arrays.supported_struct_arrays`. O `k_em_handles_*` citado num comentário virou `handles_*`.
- `shared.k`: `import emit.generic;` e `put_mangled` chama `emit.generic.generic_out`. Nada mais.
- `emit_types.h`: saíram os 25 protótipos das funções que viraram módulo. Os comentários
  de documentação ficaram, como no L4. Os comentários que citavam `array.c`, `index.c` etc. passaram para os nomes `.k`.
- `emit_internal.h`: o facade ganhou os `#include` dos oito cabeçalhos gerados, e o comentário diz quais são `.k`.
- Chamadas renomeadas em `tools/cgen/src`: `emit/files.c`, `emit/emit.c`, `emit/instance.c`, `emit/uses.c`,
  `emit/use_paths.c`, `emit/defer.c`, `emit/parallel.c` e `engine/parser/parser_islands.c` (um comentário). A
  `#define skip k_em_skip` de `files.c` virou `#define skip emit_generic_skip`.
- `tools/cgen/bootstrap/engine/emit/`: regenerado com `make -C tools/cgen bootstrap`, com o `cgen` do `PATH`, como o
  `test/cgen/bootstrap.sh` faz.
- `engine/README.md`: nenhuma linha citava os oito arquivos, então não mudou. Ele ainda cita
  `emit_shared_named_island_at` (nome do L4), fora da tabela deste cartão; não mexi.

## Desvios e movimentos

1. **Ciclo `emit.shared` ↔ `emit.generic`, resolvido sem mover `put_mangled`.** `put_mangled` (em `shared`) chama
   `generic_out`, e `generic` chamava `tok` e `declared_at` de `shared`. A alternativa de mover `put_mangled` para cima
   foi descartada: `put_range` (de `shared`) chama `put_mangled` e tem 33 usos em C, e a cascata levaria boa parte do
   `shared`. Escolhi:
   - `generic.k` não importa mais `emit.shared`. Ele tem uma cópia privada `priv KToken tok(...)` (a mesma linha de
     `emit.shared.tok`, com comentário dizendo por quê).
   - `uses_share` (a única função de `generic` que usava `declared_at`) foi movida para o fim de `decls.k`, e sua
     chamada passou a `emit.generic.skip` e `emit.generic.generic_out`. Isso é um movimento de função, registrado na
     tabela. A C-name muda para `emit_decls_uses_share`.
   - `shared.k` passa a importar `emit.generic` (para `put_mangled`). Sem ciclo: `generic` não importa nada de `emit`.
   O `cgen` recusa o ciclo com `circular-import` (dificuldade 1).
2. **`decls.k` importa `emit.arrays` e `emit.generic`** (não é desvio de ciclo: `decls` já era a camada de cima, e nem
   `arrays` nem `generic` importam `decls`).
3. **Renomeações além da tabela**: `constexpr_value` (static, do `index.c`) → `constexpr_of`; `ARROW` (macro) →
   `EMIT_ARROW` (dificuldade 4); locais `module` → `in_module` e `dim` → `is_dim_verb` no `core.k` (dificuldade 2).
   Em `index.c`, `constexpr_value` era `static`, e o `pub` do mesmo nome era só um embrulho dele; eu renomeei o `static`
   e mantive o `pub`, para não mudar a API que `parallel.c` usa.
4. **Tipos e macros locais ficaram nos `.k`** (`typedef` de `ArrayDecl`, `ElseParts`, `Span`, `Use`, `Decl`, `Word`,
   `Sugar`, `Call`, `Plan`; `#define` de `NO_TOKEN`, `MAX_RANK`, `DIGITS_MAX`, `TEXT_CAP`, `GENERIC_NAMES_CAP`,
   `MAX_WORDS`, `NO_WORDS`). O cartão fala de "tipos e macros em `emit_types.h`" só para o `emit_internal.h` antigo; para
   os tipos locais de cada `.c` não há regra. Ficaram nos `.k` porque é a forma mais simples que o `cgen` aceita. Efeito
   colateral: o `cgen` escreve esses tipos e diretivas no `emit_<módulo>.type.h`, que o facade inclui, e assim todos os
   `.c` de `emit/` os veem (dificuldade 4). Os `typedef`s viraram `emit_indexing_Span` etc. no C gerado. Dúvida 2.
5. **Contorno de um erro do `cgen` (`WORKAROUND`)**: `split_outer(..., d->dim, ...)` (campo-vetor C, `Span dim[MAX_RANK]`)
   virou `&d->dim` no C gerado, e isso dá `incompatible pointer type` (dificuldade 5). Usei `&d->dim[0]`, com o
   comentário `/* WORKAROUND: ... */`. O achado vai para `achados/` como candidato, não resolvido aqui.
6. **Protótipos e alias de macro**: os protótipos saíram de `emit_types.h`; o `generic.k` não tem mais o alias
   `#define skip k_em_skip`. A `files.c` mantém `#define skip emit_generic_skip`, que é de C e é válido.
7. **Comentários de nomes de arquivo** (`array.c`, `index.c`, `else.c`, `generic.c`, `supported.c`, `subscript.c`,
   `core.c`, `rangelit.c`) em `tools/cgen/src` foram trocados pelos `.k`, por `sed` simples (só nomes de arquivo, sem
   mexer em código). `emit/emit.c:6` ainda diz `lines.c`, sobra do L4, fora do meu escopo; não mexi.

## Dificuldades com o `cgen` ao compilar os `.k`

Só o que o `cgen` disse (ou o C mostrou), na ordem em que apareceu.

1. **`circular-import`** (ao importar `emit.shared` dentro de `generic.k`, que já era carregado por `shared.k`):
   ``` generic.k:9:1: error: module `emit.shared` is already being loaded: importing it here closes a cycle [circular-import] ```.
   Dupla causa: a aresta era real (ver desvio 1). O que tentei: nada além do grafo; o que funcionou: tirar `generic.k`
   da dependência de `shared` (cópia de `tok`) e mover `uses_share` para `decls.k`.
2. **`keel-name-shadowed` (aviso)** nos locais `module` e `dim` de `core.k`:
   ``` core.k:175:10: warning: `module` is a keel word or the qualifier of an import ... [keel-name-shadowed] ```
   e a mesma para `dim` em `core.k:178:10`. O que tentei: nada além de ler a regra. O que funcionou: renomear para
   `in_module` e `is_dim_verb`; zero avisos.
3. **`duplicate-verb-arity` (erro)**: ao converter o `static bool constexpr_value` e o `pub bool k_em_constexpr_value`
   (que vira `constexpr_value`) no mesmo módulo:
   ``` indexing.k:443:6: error: a second definition of `constexpr_value` at this arity: arity is the only thing that overloads a verb (spec §4.4, rule 3), so one of the two is unreachable [duplicate-verb-arity] ```.
   Bom diagnóstico. O que funcionou: o `static` virou `constexpr_of` (o `pub` ficou com o nome da tabela).
4. **`#define` de um `.k` vaza para os `.c` que incluem o facade** (erro real, C). Um `#define ARROW` em `core.k`, `elses.k`
   e `subscript.k` (e os três com grafias diferentes da sequência UTF-8, `\xE2` e `\xe2`) foi emitido em
   `gen-k/engine/emit/emit_core.type.h:12` (e nos outros dois `.type.h`), e o facade o inclui. Resultado:
   ``` emit/subscript.k:32: warning: "ARROW" redefined ``` e, em `parallel.c:184`, `static const char ARROW[] = ...`
   vira `emit/core.k:55:15: error: expected identifier or ‘(’ before string constant`. O que tentei: manter o nome, e
   ver a falha. O que funcionou: `EMIT_ARROW`, com o mesmo texto nos três `.k` (texto idêntico não gera aviso), e o
   `ARROW` dos `.c` de `emit/` (`extent.c`, `uses.c`, `parallel.c`) continua local. Achado candidato: a diretiva de um
   `.k` deveria ficar no próprio `.c` do módulo, e não no `.type.h` público. Repro: a `.type.h` citada acima.
5. **Campo-vetor C passado como argumento sai com `&`** (aviso de tipo, e um desvio do que o `.k` diz):
   ``` emit/indexing.k:159:68: warning: passing argument 4 of ‘emit_indexing_split_outer’ from incompatible pointer type ```
   com `note: expected ‘emit_indexing_Span *’ but argument is of type ‘emit_indexing_Span (*)[8]’`. O C gerado tinha
   `split_outer(..., &d->dim, ...)`. Repro mínimo, fora do repositório: `/tmp/keel-l5-tools/repro/x/d.k` (`priv bool
   f(Sp *o)`, `Sp dim[4]` num `typedef struct`, e `return f(d->dim);`): o C gerado é `return x_d_f(&d->dim);`. Também
   sai com outro nome (`/tmp/keel-l5-tools/repro/x/e.k`, campo `xs`): `f(d->xs)` vira `f(&d->xs)`. Com `&d->dim[0]`
   (`x/w.k`) o `cgen` escreve o que eu escrevi. O contorno está no `indexing.k` (desvio 5). Candidato a bug.
6. **Um comentário de um `.k` virou dependência** (erro de processo, meu, do meu script de conversão): a palavra
   `emit.shared.tok` num comentário de `generic.k` fez o script importar `emit.shared`, e o `cgen` recusou (dificuldade 1).
   Corrigido à mão: o `import` saiu. Os outros `.k` foram conferidos um a um (`import` contra uso real).
7. **`base-not-found`** ao rodar um `cgen` copiado para fora da árvore (já registrado no L4). Para o repro usei
   `--base-dir /home/andre/code/cprojects/keel/base`.
8. **`bootstrap/` velho**: o `make check` (dentro do `verify.sh`) falhou com `bootstrap/ is stale` até eu rodar
   `make -C tools/cgen bootstrap`. Não é do `cgen`; é a ordem das etapas (o bootstrap é regenerado depois de qualquer
   edição de `.k` ou de `emit_types.h`).
9. **Acertos sem aviso**: `priv` de função `static`, `import_c <string.h>`, `(Edit){ .kind = ... }`, qualificadas
   `emit.shared.tok(...)` dentro de expressões, `emit.decls.emit_import`, `import_c "engine/names.h"` e
   `import_c "engine/symtab.h"` (os dois são cabeçalhos com `#include` em C, sem problema), e `#define` de constantes
   de um `.k` (ver dificuldade 4 para o efeito colateral).

## Dúvidas e incoerências do cartão

1. **"o retrato"**: o cartão diz "Só mudam os arquivos, os módulos e o retrato" (em "Segue exatamente o cartão L4"). Não
   entendi o que é "retrato"; supus que é o snapshot de comportamento (`/tmp/keel-snap-L5`), e não mudei nada nele.
2. **Tipos e macros locais** (desvio 4): o cartão só fala dos cabeçalhos e de `emit_types.h`. Não sei se o destino
   preferido é `emit_types.h`, que daria os tipos a todo o `emit/`, ou se devem ficar nos `.k`, como fiz. Os `.k`
   vazam para o facade pelo `.type.h` (dificuldade 4), o que faz a escolha ter custo.
3. **Ciclo** (desvio 1): a regra "mover a função que está embaixo" não coube sem cascata. Fiz um movimento de função
   para `decls.k` e uma cópia de `tok`. Confirmar se o orquestrador prefere outra forma (por exemplo, mover `put_mangled`
   e `put_range` para `lines.k`).
4. **`supported.supported`**: a função pública do módulo `emit.supported` tem o mesmo nome do módulo. O `cgen` aceitou;
   registro só como estranheza do nome C (`emit_supported_supported`).
5. **Achados candidatos para `achados/`**: (a) `&` indevido em campo-vetor passado como argumento (dificuldade 5, com
   repro); (b) diretiva de `.k` no `.type.h` público (dificuldade 4). Não criei o relatório em `achados/`, por ser de
   fora do cartão.
6. **Nome `emit_shared_named_island_at`** continua no `engine/README.md` (linha 448), nome do L4 fora da tabela deste
   cartão. Não mexi.
