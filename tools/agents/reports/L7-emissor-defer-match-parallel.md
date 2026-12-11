<!--
   FILE: L7-emissor-defer-match-parallel.md
   DESC: L7: `defer`, `match` e `parallel` do emissor em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L7: `defer`, `match` e `parallel` do emissor em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L7` termina com `ALL OK`, e
`sh test/cgen/bootstrap.sh` diz `bootstrap/ is current`. Há duas decisões que o cartão não cobre, listadas em
"Dúvidas e incoerências do cartão" (itens 1 e 5): o ciclo `defer_scope` ↔ `match` foi quebrado movendo duas
funções, e as mensagens de limite do emissor passaram a citar o arquivo novo. Nada foi commitado.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L7`:

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L7
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
38 modules, bootstrap/ is current
```

Testes das áreas afetadas (`sh test/run.sh cli`, `unit`, `lex`, `parse`, `diag`, `gen`): todos com `0 fail`. A
`cli` inclui `limit_messages.sh`, que tem as mensagens de limite alteradas (ver abaixo).

Nomes antigos: `grep -rnwE` com os 12 `k_em_*` da tabela e com `emit_defer_scope_jump_target` e
`emit_defer_scope_lowered_exit` em `tools/cgen/src` e `test/cgen` (sem `bootstrap/`): nada. Nomes de arquivo
`defer.c`, `match.c`, `parallel.c` em `tools/cgen/src` e `test/cgen`: nada (ver a lista de mudanças).

## Tabela de nomes (antigo → módulo.nome → nome C)

Gerada a partir das definições não `static` de `defer.c`, `match.c`, `parallel.c` (HEAD `23bb2966`), antes de
qualquer edição. Os `static` viram `priv` com o mesmo nome. As duas últimas linhas são funções que **saíram** de
`defer_scope.k` (L6) por causa do ciclo (ver "Ciclos").

| Antigo (HEAD) | Módulo.nome | Nome C |
| :-- | :-- | :-- |
| `k_em_edits_defer` | `emit.defers.edits_defer` | `emit_defers_edits_defer` |
| `k_em_handles_defer` | `emit.defers.handles_defer` | `emit_defers_handles_defer` |
| `k_em_match_break_owner` | `emit.matches.match_break_owner` | `emit_matches_match_break_owner` |
| `k_em_handles_match` | `emit.matches.handles_match` | `emit_matches_handles_match` |
| `k_em_edits_match` | `emit.matches.edits_match` | `emit_matches_edits_match` |
| `k_em_handles_parallel` | `emit.parallels.handles_parallel` | `emit_parallels_handles_parallel` |
| `k_em_parallel_worker_target` | `emit.parallels.parallel_worker_target` | `emit_parallels_parallel_worker_target` |
| `k_em_edits_parallel` | `emit.parallels.edits_parallel` | `emit_parallels_edits_parallel` |
| `k_em_parallel_cut` | `emit.parallels.parallel_cut` | `emit_parallels_parallel_cut` |
| `k_em_handles_worker_exit` | `emit.parallels.handles_worker_exit` | `emit_parallels_handles_worker_exit` |
| `k_em_edits_worker_exit` | `emit.parallels.edits_worker_exit` | `emit_parallels_edits_worker_exit` |
| `k_em_parallel_interrupted` | `emit.parallels.parallel_interrupted` | `emit_parallels_parallel_interrupted` |
| `emit_defer_scope_jump_target` (saiu de `defer_scope.k`) | `emit.matches.jump_target` | `emit_matches_jump_target` |
| `emit_defer_scope_lowered_exit` (saiu de `defer_scope.k`) | `emit.defers.lowered_exit` | `emit_defers_lowered_exit` |

Arquivos: `defer.c` → `defers.k` (`emit.defers`); `match.c` → `matches.k` (`emit.matches`); `parallel.c` →
`parallels.k` (`emit.parallels`). Os plurais evitam as palavras do keel `defer`, `match`, `parallel`.

Regra de nomes: `k_em_<x>` → `<x>` (o módulo é o namespace), como no L5 (`emit_elses_edits_else`). Os `static`
mantêm o nome e viram `priv`. Dentro de cada módulo a `priv` `put` de `parallels` tem o nome C `emit_parallels_put`
(a regra de `priv` dos módulos anteriores).

## Grafo de dependências

Antes (HEAD):

- `defer.c` → `defer_scope` (`block_open`, `block_close`, `at_fn_scope`, `close_square`, `word_like`, `same_text`,
  `fn_of`, `lowered_exit`), `indexing` (`edits_index`), `shared`.
- `match.c` → `defer_scope` (`block_close`, `jump_target`), `mangle` (`decl`), `extents` (`column_set`), `shared`.
- `parallel.c` → `defer_scope` (`block_close`), `indexing` (`constexpr_value`), `shared`.
- `defer_scope.k` → `match.c` (`k_em_match_break_owner`, chamada dentro de `jump_target`).

**Ciclo:** `defer_scope` ↔ `match`. `defer_scope.jump_target` chama `match_break_owner`, e `match.c` chama
`jump_target`. Os outros pares não se ciclam.

Depois:

- `defers` → `defer_scope`, `indexing`, `matches`, `shared`.
- `matches` → `defer_scope`, `extents`, `mangle`, `shared`.
- `parallels` → `defer_scope`, `indexing`, `shared`.
- `defer_scope` → `shared` (só; deixou de importar `matches`).
- `lines` → `parallels` (novo: `parallel_cut`), `shared`, `constexpr_block`, `writer`.
- `supported` → `defers`, `matches`, `parallels` (e os já portados).
- `emit_internal.h` ganhou os `#include` de `emit_defers.h`, `emit_matches.h` e `emit_parallels.h`.

Nenhum `circular-import`: o `cgen` aceitou o grafo final sem erro desse tipo.

## Funções movidas (de onde, para onde, linhas)

- `jump_target` (`KEmJump`, público): `defer_scope.k` linhas 162-183 (HEAD) → `matches.k:523`. Motivo: é a única
  ligação de `defer_scope` com `match` (ver "Dúvidas"). O corpo ficou igual, exceto as chamadas: `k_em_match_break_owner`
  → `match_break_owner` (local), `goto_target`/`exit_target` → `emit.defer_scope.goto_target`/`exit_target` (já
  públicas em `defer_scope`).
- `lowered_exit` (`KEmExit`, público): `defer_scope.k` linhas 185-199 (HEAD) → `defers.k:725`. Motivo: o único
  chamador é `defer.c`; ficou em `defer_scope`, ele chamaria `emit.matches.jump_target`, e o ciclo voltaria. Chamada
  a `jump_target` agora é `emit.matches.jump_target`.
- `defers.k:301` (`plan_of`): a chamada a `jump_target` passou de `emit.defer_scope.jump_target` para
  `emit.matches.jump_target`.

Nenhuma cópia: cada função existe em um lugar só. **Não** foi criado `emit/common.k`: ver "Dúvidas".

## O que mudou, arquivo por arquivo

- `defer.c` → `defers.k` (`git mv`; 791 → 815 linhas). Cabeçalho: `module emit.defers;`, `import` de `defer_scope`,
  `indexing`, `matches`, `shared`; `import_c` de `<string.h>`, `emit_types.h` e `lexer.h`. `static` → `priv`.
  `k_em_edits_defer`/`k_em_handles_defer` → sem prefixo. `typedef ... Plan` → `DeferPlan` (ver dificuldade 6).
  Recebeu `lowered_exit`.
- `match.c` → `matches.k` (`git mv`; 723 → 756 linhas). Cabeçalho com `defer_scope`, `extents`, `mangle`, `shared`.
  Recebeu `jump_target`. `match_break_owner`, `handles_match`, `edits_match` sem prefixo. `word_like` e `same_text`
  continuam privados (ver dúvida 3).
- `parallel.c` → `parallels.k` (`git mv`; 546 → 550 linhas). Cabeçalho com `defer_scope`, `indexing`, `shared`.
  A macro `LIT` passou a chamar `emit_parallels_put` (ver dificuldade 5). A variável local `win` virou `is_win`
  (ver dificuldade 1). `k_em_type_symbol` (função C de `uses.c`, fora do módulo) continua com o nome antigo.
- `defer_scope.k` (200 → 160 linhas): saíram `jump_target` e `lowered_exit`. Nenhum outro conteúdo mudou.
- `lines.k`: `import emit.parallels;`; `k_em_parallel_cut` → `emit.parallels.parallel_cut`.
- `supported.k`: `import emit.defers`, `emit.matches`, `emit.parallels`; as chamadas `handles_*` qualificadas.
- `emit_types.h`: saíram os protótipos dos 12 `k_em_*` dos três módulos, e os comentários de cabeçalho
  `/* match.c: ... */`, `/* parallel.c: ... */`, `/* defer.c: ... */` que os acompanhavam. Os protótipos de
  `k_em_type_symbol`, de `k_em_edits_foreach` etc. ficam.
- `emit_internal.h`: `#include` de `emit_defers.h`, `emit_matches.h` e `emit_parallels.h`.
- `emit.c` (tabela de funções `edits`), `uses.c` (`emit_parallels_parallel_interrupted`,
  `emit_parallels_handles_parallel`): chamadas renomeadas para o nome C.
- `indexing.k`: uma linha de comentário (443), que citava `parallel.c` (ver dúvida 4).
- `tools/cgen/src/engine/README.md`: linha 439 (texto histórico), `defer.c` → `defers.k`.
- `test/cgen/cli/limit_messages.sh` e as duas mensagens em `defers.k:167` e `parallels.k:162`: o texto
  "(MAX_CAP in engine/emit/defer.c)" virou "(MAX_CAP in engine/emit/defers.k)" e o mesmo para `parallel.c` →
  `parallels.k` (ver dúvida 5).
- Comentários de `defer_scope.k:2`, `emit_types.h:17` e `:183`: citações de arquivo `.c` → `.k`.
- `tools/cgen/bootstrap/`: regenerado com `make -C tools/cgen bootstrap`.

## Dificuldades com o `cgen` ao compilar os `.k`

Só o que o `cgen` disse (ou o C mostrou), na ordem em que apareceu.

1. **`keel-name-shadowed` (aviso, 4 vezes na mesma linha)**:
   ``` parallels.k:494:14: warning: `win` is a keel word or the qualifier of an import: where it stands as a construction, keel still reads the construction [keel-name-shadowed] ```
   O que tentei: nada além de ler a regra. O que funcionou: a variável local `bool win = word(ast, kw, "win");`
   virou `is_win` (e o `if (!win)` na linha 500). Zero avisos. (A repetição de 4 vezes é o mesmo ponto
   reportado por cada uso da palavra; o cgen não deduplica.)
2. **`implicit declaration of function 'type_symbol'` e `undefined reference to type_symbol`** (erro meu, do meu
   script de renomeação, não do `cgen`): o `sed` `k_em_X → X` pegou também `k_em_type_symbol`, que é função C de
   `uses.c`, fora do módulo. O que funcionou: restaurar `k_em_type_symbol` em `matches.k` e `parallels.k`. Não
   é bug do `cgen`.
3. **Link com objeto antigo depois de mudar um `.k`** (`collect2: error: ld returned 1`, `referência não definida
   para "type_symbol"` em `emit/parallels.k:213`): a segunda passada de `make -C tools/cgen -j8` linkou sem erro
   (o `gen-k/…/emit_parallels.c` já tinha `k_em_type_symbol`, mas o link acusou o símbolo antigo). Repro: editar um
   `.k` com um nome novo, rodar `make -C tools/cgen -j8` (rc 2), rodar de novo (rc 0). Mesma forma do item 3 do
   L6; uma dúvida, não um bug confirmado.
4. **Macro `#define` que chama função `priv` do próprio módulo**: `#define LIT(w, q, s) put(w, q, s, ...)` seria
   texto C e chamaria `put` pelo nome keel, enquanto a função sai como `emit_parallels_put`. O que fiz: escrevi o
   nome C na macro, `emit_parallels_put`, e o build passou. Não testei a forma com o nome keel; a regra que sigo
   é a de que a macro é texto C. Vale registrar como uso.
5. **`typedef` local num `.k`** (`Cap`, `Defer`, `DeferPlan`, `Match`, `Par`): o `cgen` aceitou sem aviso.
6. **`Plan` colide com `Plan` de `core.k`**: o `typedef struct {...} Plan` de `defer.c` tem o mesmo nome do
   `typedef` de `emit.core` (`core.k:153`), e os `.type.h` são incluídos juntos pelo facade. Renomeei para
   `DeferPlan` **por precaução**, antes de compilar; não testei se o `cgen` ou o `gcc` reclamariam sem a troca.
7. **`static const char ARROW[]` dentro de uma função** (`parallels.k:188`): aceito; o corpo é C e passa intacto.
8. **Acertos sem aviso**: `priv` de função `static`; chamadas qualificadas `emit.shared.tok(...)`,
   `emit.defer_scope.goto_target(...)`, `emit.matches.jump_target(...)` dentro de expressões; `import_c` de
   `<string.h>`, `"engine/names.h"`, `"engine/symtab.h"`, `"engine/lexer/lexer.h"`.

## Dúvidas e incoerências do cartão

1. **Ciclo `defer_scope` ↔ `match`: decisão tomada, precisa de confirmação.** O cartão manda mover a função de baixo
   para o módulo de que os dois dependem, sem cópia. A função que causa o ciclo é `k_em_match_break_owner`, mas
   ela depende de `analyze`, do tipo `Match` e de toda a análise de `match.c` (cerca de 400 linhas, usadas também
   por `handles_match`). Movê-la para `defer_scope` levaria a análise para o módulo que deveria ser o mais baixo;
   criar outro módulo para isso não é permitido pelo cartão (a análise pertence a `match`). A saída que não copia
   nada e não muda API foi mover o **único** chamador do ciclo, `jump_target`, para `matches`, e `lowered_exit`
   para `defers` (o único chamador dele é `defer.c`). Isso desfaz a aresta `defer_scope → matches`. Se o
   orquestrador preferir outro desenho (por exemplo, `jump_target` recebendo o dono do `break` como parâmetro,
   o que muda a API), é só me dizer.
2. **`emit.common` não foi criado.** O cartão permite criar `emit/common.k` para funções usadas por dois ou mais
   dos três módulos. Os duplicados que existem são `word`, `ident`, `line_start`, `starts_line`, `ends_line`,
   `put`, `put_uint` (char*) em `matches.k` e `parallels.k` (e `word` em `defers.k`), com corpos idênticos, mais
   `word_like` e `same_text` em `matches.k` que **não** são idênticos aos de `defer_scope` (a versão de
   `matches` não testa `i >= tokens.len`). Nenhum ciclo exigiu o módulo, então mantive cada cópia `priv` como já
   estava, sem mudar comportamento. Se quiser a deduplicação, é um passo a mais, com o `verify.sh` depois.
3. **`word_like` e `same_text` em `matches.k`** ficaram privados (não trocados pelos de `defer_scope`), pelo motivo
   do item 2: a versão de `defer_scope` é diferente na borda.
4. **`indexing.k:443`**: uma linha de comentário, fora da lista do cartão, passou de `parallel.c` para `parallels.k`.
   É a mesma regra que o L6 seguiu para citações de arquivo; se não quiser, é só reverter a linha.
5. **Texto das mensagens de limite.** `(MAX_CAP in engine/emit/defer.c)` virou `defers.k`, e `(MAX_CAPS in
   engine/emit/parallel.c)` virou `parallels.k`, em `defers.k:167`, `parallels.k:162` e
   `test/cgen/cli/limit_messages.sh`. É texto de diagnóstico do `cgen`, mas não está citado em nenhum normativo nem
   em golden (conferi com `grep` no repositório). Se não puder mudar texto de diagnóstico nesta versão, reverto e
   deixo a citação antiga, que então é a única referência a um arquivo que não existe mais.
6. **Nome da tabela: o nome do módulo repete o `edits`/`handles`.** Segui o L5 (`emit_elses_edits_else`), então
   `emit_defers_edits_defer` e `emit_parallels_edits_parallel` ficam com a palavra do módulo duas vezes. É
   consistente, mas feio; se quiser, a regra pode passar a tirar o prefixo `edits_`/`handles_` do nome C.
7. **A palavra `win` nos comentários** de `parallels.k` (linhas 21 e 483) é a do texto do `parallel` (`win;`), e
   não foi mudada.

## Linhas antes e depois, por módulo

| Antes (HEAD) | Linhas | Depois | Linhas |
| :-- | --: | :-- | --: |
| `defer.c` | 791 | `defers.k` | 815 |
| `match.c` | 723 | `matches.k` | 756 |
| `parallel.c` | 546 | `parallels.k` | 550 |
| `defer_scope.k` (L6) | 200 | `defer_scope.k` | 160 |
