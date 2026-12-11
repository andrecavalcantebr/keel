<!--
   FILE: L2-names-instances-ast.md
   DESC: L2: `names`, `instances` e `ast` em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L2: `names`, `instances` e `ast` em keel (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L2` termina
com `ALL OK`, e `sh test/cgen/bootstrap.sh` diz `bootstrap/ is current`. Nada foi commitado.

## Saídas finais

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L2
ALL OK
```

```
9 modules, bootstrap/ is current
```

Conferências do cartão: `src/engine/names.c`, `instances.c` e `ast.c` não existem mais;
`names.h` e `instances.h` foram removidos de `src/engine/`; `grep -rnw` pelos 16 nomes antigos
não acha nada em `src` nem em `test/cgen`, exceto em `src/engine/README.md` (ver dúvidas).

## O que mudou, arquivo por arquivo

- `engine/names.c` → `engine/names.k` (`git mv`), módulo `names`. 168 linhas de C → 176 de `.k`
  (inclui o cabeçalho de comentário). Os oito `pub` do cartão. As funções `static`
  (`module_qualifier` interna) viraram `priv`, com o nome `walk_qualifier` (ver dúvida 2). O local
  `KLexer lexer` virou `lx`; o local `bool primitive` virou `prim` (colidiria com `names.primitive`);
  o local `names[]` virou `words` (colidiria com o nome do módulo); `module` virou `owner`.
- `engine/instances.c` → `engine/instances.k` (`git mv`), módulo `instances`. 128 → 136 linhas.
  `pub collect` e `pub spec_symbol`. `static` → `priv` (`append`, `text`, `qualifier`,
  `dimension`, `type_name`). O parâmetro `diag` virou `sink`; o parâmetro `text` de
  `spec_symbol` virou `src`; `lexer` virou `lx`; o local `module` virou `mod`.
- `engine/ast.c` → `engine/ast.k` (`git mv`), módulo `ast`. 520 → 536 linhas. Seis `pub`:
  `parse`, `parse_headers`, `collect`, `decl_slots`, `index_decls`, `decl_named`. Os helpers
  `static` viraram `priv`; o `static bool parse` interno virou `priv scan_file` (dúvida 2).
  `k_lexemes` ficou em C dentro de `priv extern_c { ... }` (dúvida 1). O parâmetro `ast` das três
  funções de índice virou `a`.
- `engine/ast.h` → `engine/ast_types.h` (`git mv`): guarda `CGEN_ENGINE_AST_TYPES_H`, `struct KAst`
  e os protótipos dos quatro `k_` que continuam em C (`k_lexemes`, `k_resolve_imports`,
  `k_check_delimiters`, `k_dump_ast`). Saíram os seis protótipos que viraram módulo, com os
  comentários deles (os comentários foram para `ast.k`). 68 → 56 linhas.
- `engine/names.h`, `engine/instances.h`: removidos (`git rm`).
- Chamadas renomeadas por `sed -E` com `\b` nas 21 fontes de `src/**/*.c|h` e `test/cgen/**/*.c`
  que as usavam, incluindo comentários que citam os nomes.
- `test/cgen/unit/parser/parser_dump.sh`: compilava `engine/ast.c` direto. Agora compila
  `tools/cgen/gen-k/engine/ast.c` (o C gerado). Sem isso, o teste não compila.
- Comentários que citavam o arquivo antigo: `src/tool/tool.c:112` e `src/engine/emit/files.c:15`
  trocaram `ast.c` por `ast.k`.
- `tools/cgen/bootstrap/engine/`: renovado com `make -C tools/cgen bootstrap` (novos
  `names.*`, `instances.*`, `ast.*`).

### Trocas de `#include` (quebra de ciclo)

Não houve troca para quebrar ciclo: `ast_types.h` não inclui `engine/ast.h` e `loader.h` não
inclui `ast.h` (só declara `struct KAst`). Uma inclusão foi acrescentada: `names.k` passou a
importar `engine/ast_types.h`, porque `walk_qualifier` lê `module->ast->symbols`, e o `cc` exige a
definição de `struct KAst` (`names.k:102:40: error: invalid use of undefined type 'const struct
KAst'`). Não é ciclo: `ast_types.h` não depende de `names`.

## Dificuldades com o `cgen` ao compilar os `.k`

Só registro o que o `cgen` disse de fato. Vários nomes foram trocados **antes** de eu rodar o
`cgen` no módulo (ver "Ordem de trabalho"), então não os vi acusados.

1. **`role-missing` na devolução de `lexer.next` (`ast.k`, `reenter`).**
   - Mensagem: `the body returns something that comes from 'lx': the signature needs 'parent' on 'lx' [role-missing]`, e a mesma para `child` no resultado.
   - O que tentei: nada de início; o `reenter` original é `return lexer_next(lexer, pp);`, e
     virou `return lexer.next(lx, pp);`.
   - O que funcionou: `priv child KToken reenter(const KAst *a, size_t i, parent KLexer *lx, TKPpKind *pp)`.
     Papéis não aparecem no C (spec §4.12, regra 13).
   - Repro mínimo para o `cgen` (em `/tmp/l2rep/engine/r13.k`, fora do repositório):
     ```
     module r13;
     import_c "engine/lexer/lexer_types.h";
     import lexer;
     priv KToken wrap8(KLexer *lx, TKPpKind *pp) { return lexer.next(lx, pp); }
     ```
     dá o erro acima. Não reproduz com a chamada no mesmo módulo, nem com outra função de
     módulo importado que recebe `int *` e devolve `int *` (`r4`), nem com `keel_slice_char`
     (`r8`). Ou seja: a análise trata uma chamada qualificada a `lexer.next` como dependente de
     `lx`, e `lexer.next` não tem papel escrito. Se a análise está certa, o achado é a spec; se
     não, é bug do `cgen`. Deixo para o orquestrador decidir.
2. **`keel-name-shadowed` no identificador `module` (`names.k`, três ocorrências).**
   - Mensagem: `` `module` is a keel word or the qualifier of an import ... [keel-name-shadowed] `` (linhas 73, 142 e 164 do arquivo como escrito, nos locais `const KModule *module`, `module = ...` e `keel_slice_char module=...`).
   - O que tentei: renomear para `owner` com `sed` nas linhas das três funções (cuidando de não tocar `a->module`, que é campo de `KAst`).
   - O que funcionou: depois da troca, o `cgen` passou sem aviso neste arquivo, e a suíte inteira passou com o comportamento do snapshot.
3. **`static-without-visibility`: não observado no porte.** Eu já tinha convertido `static` → `priv`
   quando rodei o `cgen`. Reproduzi a regra em `/tmp/l2rep/engine/r1.k` (`static int h(void)`
   com `pub int f(void)` chamando `h`): o aviso aparece, com `rc=0`. Ou seja, o aviso é o mesmo
   que L1 registrou.
4. **`duplicate-verb-arity`: não observado no porte, mas reproduzido.** `pub int f` com `priv int f`
   no mesmo módulo (`/tmp/l2rep/engine/r2.k`) dá `a second definition of 'f' at this arity ... [duplicate-verb-arity]`,
   com `rc=1`. Isso confirma por que os helpers `static` de `names` e `ast` foram renomeados
   (dúvida 2): sem renomear, seria esse erro.
5. **Pré-renomeações não observadas:** o parâmetro `diag` (módulo `diag` importado em `instances`),
   o local `lexer` (módulo `lexer`), o local `token` (módulo `token`) e o parâmetro `text` de
   `spec_symbol` foram trocados antes de qualquer `cgen`. O `cgen` não disse nada sobre eles,
   porque não os vi acusados. Não sei se teriam sido acusados.
6. **Erro do `cc` (não é do `cgen`):** `names.k` sem `import_c "engine/ast_types.h"` (ver acima).
   Também, na minha primeira versão do `instances.k`, meu próprio `sed` `\bmodule\b` → `mod` trocou o
   campo `a->module` do `KAst` (`instances.k:98:62: error: 'KAst' has no member named 'mod'`) e,
   por isso, o texto de uma mensagem de diagnóstico (`split the module`). Os dois foram corrigidos;
   o `sed` foi reconferido pela suíte.

## Dúvidas e incoerências do cartão

1. **`k_lexemes` não está em outro arquivo.** O cartão diz que `k_lexemes` continua em C "em
   outros arquivos", mas ele é definido em `ast.c`, o mesmo arquivo que vira `ast.k`. Escolhi
   manter a função em C dentro de `ast.k` com `priv extern_c { ... }` (spec §4.1, regra 12: `priv`
   compõe o `.c`; §2.3 e §4.1, regra 11: o conteúdo de `extern_c` não é traduzido nem sofre
   mangling). O protótipo continua em `ast_types.h`, então `tool.c` não mudou. Alternativa: criar
   um `.c` novo só para `k_lexemes`, mas o cartão não lista esse arquivo. Confirme a escolha.
2. **Nomes de helpers `static` que colidem com `pub`.** O cartão fixa os nomes dos `pub`, mas os
   `static` com o mesmo nome em C viram o mesmo símbolo (`names_module_qualifier` e `ast_parse`).
   Renomeei: `module_qualifier` interna → `walk_qualifier`; `parse` interna → `scan_file`. Não
   mudou comportamento (snapshot igual).
3. **`reenter` com papéis `parent`/`child`.** Ver dificuldade 1: o `cgen` exige papéis que não
   existiam no C original. Não é mudança de comportamento, mas é uma anotação que a spec pede e
   que o cartão não previa.
4. **`src/engine/README.md` ainda cita os nomes antigos** (linhas 42, 43, 66, 184 e 185:
   `k_parse_headers`, `k_collect_ast`, `k_collect_instances`, `k_parse_ast`). O cartão listava só
   `.c|h` e `.sh|py`; não toquei no `.md`.
5. **`src/engine/emit/mangle.h`, `writer.h`, `lexer/lexer_types.h`, `emit/emit.h`** mencionam
   `k_dump_ast` ou `k_check_delimiters` em comentários. Essas duas funções continuam em C, então
   os comentários estão certos.
6. **Os comentários de cabeçalho dos novos `.k`** (`names.k`, `instances.k`, `ast.k`) foram
   escritos por mim e descrevem os módulos. Leia se quiser conferir o texto.

## Ordem de trabalho (para o relatório de processo)

1. `git mv` dos três `.c` e do `ast.h`; `git rm` dos dois `.h`.
2. `names.k` escrito; `cgen --stop-after=gen` deu três `keel-name-shadowed` (corrigido com `owner`).
3. `instances.k` com `sed`; `cgen` deu `rc=0`.
4. `ast.k` com `sed` (e `k_lexemes` retirado para um arquivo temporário, depois recolocado dentro
   de `priv extern_c`); `reenter` recebeu `parent`/`child` após o erro do `cgen`.
5. Renomeação das chamadas (21 arquivos) e ajuste de `parser_dump.sh` e dos dois comentários.
6. `verify.sh compare` falhou três vezes antes de passar: `names.k` sem `ast_types.h` (erro do `cc`),
   o `sed` de `module` em `instances.k` (campo `a->module`), e `parser_dump.sh` apontando para
   `ast.c`. Corrigidos; depois, `make -C tools/cgen bootstrap` e `verify.sh compare` deram `ALL OK`.
   Como o `bootstrap` se refaz a partir do C gerado, refiz os dois depois dos comentários finais.

## Não feito

- Commit e push (proibido pelo cartão).
- Os normativos, `golden/`, `Makefile`, `.gitignore` não foram tocados.
- `src/engine/README.md` (dúvida 4).
