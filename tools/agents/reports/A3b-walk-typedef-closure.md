<!--
   FILE: A3b-walk-typedef-closure.md
   DESC: causa 2 do achado 3 (walk sobre typedef importado): relatório de auditoria
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# A3b — causa 2 do achado 3 (walk sobre typedef importado): relatório de auditoria

Executor: agente Haiku, a partir do cartão `tools/agents/tasks/A3b-walk-typedef-closure.md`.
Escopo: só leitura no original. Toda depuração foi feita na cópia `/tmp/a3b/cgen`
(`tools/cgen` copiado em 2026-11-27). Não rodei `verify.sh`, não rodei `make` no original, não
editei `tools/cgen/src`, não commitei.

## Resumo

- **H1 (verbo procurado no módulo da instância, `keel.slice`) está refutada como causa desta
  recusa.** No caminho do `walk` o emissor nunca consulta o módulo da instância: procura
  `<símbolo>_<verbo>` no fecho e, depois, funções do módulo corrente. Medido: `verb_symbol`
  recebe `sym=[strview]` (typedef) e não acha nada.
- **H2 (a instância `keel.slice const char` não entra no fecho de `use.k`) está confirmada**,
  mas é só metade. Medido: `closure.len=0` no `walk`.
- **Causa real (com `arquivo:linha`):** o detalhe da ilha de tipo de uma declaração local cujo tipo
  é um typedef de instância recebe o **nome manglado do próprio typedef** (`strview`), e não o
  símbolo da instância (`keel_slice_const_char`). O emissor do `walk` procura a instância por esse
  símbolo, não a acha, e recusa. Nada, no fluxo atual, registra a instância no fecho a partir de uma
  declaração (só a chamada de verbo e o texto direto `slice.slice ...` registram).
- **Uma correção de uma linha não basta.** O mesmo símbolo do detalhe é usado para renomear a
  declaração (`strview v` vira `tv_strview v`, medido no original). Trocar o símbolo para a
  instância faz o `walk` funcionar, mas a declaração passa a sair como `keel_slice_const_char v`, e
  `use.type.h` perde o include do typedef. A correção precisa separar "nome do typedef" (para a
  declaração) de "instância" (para o `walk`). Esta é a dúvida principal (seção 6).

## 1. Repro e controle (saída exata)

O comando do cartão, sem `-I`, sai com `source-outside-roots` (exit 1) porque `/tmp/w3` não é
raiz de busca. Com `-I /tmp/w3` (mesmo binário, original `tools/cgen/cgen`, versão 0.4.2) o repro
reproduz o cartão:

```
$ tools/cgen/cgen --base-dir /home/andre/code/cprojects/keel/base -I /tmp/w3 --stop-after=gen --dest-dir /tmp/a3b/g /tmp/w3/use.k
/tmp/w3/use.k:2:1: info: `types` brings from `strview`, unqualified: strview, cursor [injected-names]
cgen: error: use.k: the emitter does not cover this module's constructions yet [implementation-limit]
exit=2
```

Controle (`control.k`, sem typedef): exit 0, gera `control.c`, `control.h`, `control.type.h`,
`keel.h`, `keel.type.h`. Na sua saída, o `walk` sai como
`keel_slice_const_char_begin` / `_has_next` / `_next` e `keel_slice_cursor c`.

Cópia: `make -C /tmp/a3b/cgen` falha no alvo `base` (a cópia não tem `../transform`). Compilei só o
binário com `make -o base -o boundary cgen` (`-o` marca os alvos como atualizados; não é a
correção, é só o build da cópia).

## 2. Instrumentação (só na cópia)

`fprintf(stderr, "DBG ...")` em `foreach.c`, em `edits_walk` (antes das `verb_symbol`) e em
`verb_symbol` (na falha). Saída no repro original da cópia (sem outra mudança):

```
DBG walk sym=[strview] closure.len=0
DBG verb_symbol FAIL verb=begin sym=[strview]
DBG walk sym=[strview] closure.len=0
DBG verb_symbol FAIL verb=begin sym=[strview]
... (quatro vezes)
cgen: error: use.k: the emitter does not cover this module's constructions yet [implementation-limit]
```

No controle, o mesmo ponto mostra `sym=[keel_slice_const_char] closure.len=2`, com
`keel_slice_const_char` e `keel_outcome_keel_slice_const_char` no fecho.

Sondas adicionais (original, `-I` do diretório da sonda):

- `probe/A`: `tv.k` com só `pub typedef slice.slice const char strview;`, sem verbos próprios, e
  `use.k` com `walk (const char *p, slice.cursor c : v)` sobre `strview v`: **mesma recusa**
  (`implementation-limit`). Logo, os verbos `begin/has_next/next` de `strview.k` não têm papel na
  recusa: ela vem do typedef em si.
- `probe/C`: o controle, `slice.slice const char v`: exit 0.
- `probe/N`: `tv` com o typedef e `use.k` com `strview v = {0};` sem `walk`: original **compila a
  declaração** e emite `tv_strview v = {0};` com `#include "tv.h"` em `use.c`. Ou seja, a declaração
  de um typedef importado já é renomeada pelo símbolo do typedef; o `walk` é o único que falha.

## 3. Cadeia medida (causa confirmada)

1. **Símbolo do detalhe da ilha de tipo, para um typedef.**
   `tools/cgen/src/engine/parser/parser_islands_types.c:1638-1641`, ramo `else` de
   `isl_declaration` (declarada em `parser_islands_types.c:1616`): para `K_SPEC_NAMED_TYPE` faz
   `k_symbol_resolve(a->symbols, spec->type_name)` e `k_mangle_symbol(s, ...)`. Para um typedef
   `strview` isso dá o nome do typedef, `strview` (ou `tv_strview`, com o prefixo do módulo),
   e não a instância. A resolução da cadeia typedef → instância, que existe em
   `isl_kt_from_text_depth` (`parser_islands_types.c:113-117`), não é usada aqui.
   Esse é o ramo que o `c->inst_mode` não cobre (`parser_islands_types.c:1626-1636`, só genérico).
2. **Leitura do detalhe pelo emissor.** `tools/cgen/src/engine/emit/foreach.c:286`
   (`k_em_type_symbol` sobre o detalhe `v (strview)`) devolve `o->sym = "strview"`. Medido: `sym=[strview]`.
3. **Procura da instância no fecho.** `foreach.c:573-581` (`verb_symbol`, laço do
   `K_CLOSURE_INSTANCE`): compara `k->symbol` com `strview`. O fecho tem `closure.len=0`, então
   não acha. Medido: `FAIL verb=begin sym=[strview]`.
4. **Fallback no módulo corrente.** `foreach.c:583-592`: procura função `begin` em `e->module`
   (`use`). Não existe; devolve `false`.
5. **Recusa.** `foreach.c:662-664`: `if (!verb_symbol(...)) { e->ok = false; return; }`.
   `stop_gen.c:99` reporta `implementation-limit` com `site` vazio, como o cartão previa.

Por que o fecho está vazio (H2): `k_collect_instances` (`instances.c:103`) só aceita
`K_SPEC_MODIFIER`; `use.k` não escreve `slice.slice` em texto, então nada entra em
`a->instances`. A única outra fonte de seeds é a chamada de verbo
(`parser_islands_types.c:1182`, via `isl_record_seed` em `parser_islands.c:746`), e `walk` não é
chamada de verbo. Uma declaração de tipo alias não registra seed.

## 4. Hipóteses

- **H1: refutada como causa desta recusa.** A procura por módulo da instância existe no parser
  para chamadas (`parser_islands_types.c:651-656`, `callee_at`), mas o `walk` não passa por ali: o
  emissor usa só o símbolo do detalhe (passo 2 acima). Trocar o módulo onde se procura o verbo não
  mudaria nada, porque o símbolo já não casa com o fecho.
- **H2: confirmada em parte.** O fecho não tem a instância (`closure.len=0`). Mas a instância
  também não é encontrada pelo símbolo errado (passo 2). As duas coisas precisam mudar.

## 5. Proposta de correção (em texto, não aplicada no original)

Testei a parte que muda o símbolo e registra o seed, só na cópia. Trecho inserido em
`parser_islands_types.c`, em `isl_declaration`, antes do `else` de `K_SPEC_NAMED_TYPE`:

```c
} else if (spec->kind == K_SPEC_NAMED_TYPE && <s resolve> && s->kind == K_SYM_TYPE && s->alias.len) {
    /* um typedef de instância nomeia a instância (transparente, como em isl_kt_from_text_depth) */
    int it = isl_kt_from_text(c, a->symbols, spec->text);
    if (it >= 0 && isl_kt(c, it)->kind == KT_MODIFIER) {
        const char *ks = isl_kt_symbol(c, it);
        size_t kl = strlen(ks);
        if (kl && kl < sizeof sym) { memcpy(sym, ks, kl); n = kl; }
        if (kl && kl < K_SYMBOL_MAX) isl_record_seed(c, it, ks, K_CLOSURE_INSTANCE, isl_kt(c, it)->module);
    }
} else {
```

(Na cópia está com `fprintf` de depuração; o trecho acima é o que importa. `<s resolve>` é
`k_symbol_resolve(a->symbols, spec->type_name)` com checagem de nulo.)

**Esta proposta não está completa**, e não a recomendo como está: ver 6.

## 6. Saída do teste na cópia

Com o trecho acima (`make -o base -o boundary cgen` na cópia):

```
$ /tmp/a3b/cgen/cgen --base-dir /home/andre/code/cprojects/keel/base -I /tmp/w3 --stop-after=gen --dest-dir /tmp/a3b/g /tmp/w3/use.k
/tmp/w3/use.k:2:1: info: `types` brings from `strview`, unqualified: strview, cursor [injected-names]
exit=0
```

O `walk` agora emite (medido em `/tmp/a3b/g/use.c` na geração completa):

```c
{   keel_slice_const_char keel__c0 = v; strview.cursor c = keel_slice_const_char_begin(keel__c0); while (keel_slice_const_char_has_next(keel__c0, &c)) { const char *p = keel_slice_const_char_next(keel__c0, &c); (void)p; } }
```

Ou seja, chama os verbos da instância, como o controle e como `keel-c-backend.md` §5.11.

Mas a compilação completa **falha** (`--dest-dir` sem `--stop-after`, depois `gcc`):

```
use.k: In function ‘use_main’:
use.k:4:5: error: unknown type name ‘strview’
use.k:5:9: error: unknown type name ‘keel_slice_const_char’
use.k:5:45: error: ‘strview’ undeclared (first use in this function)
use.k:5:59: error: expected ‘;’ before ‘c’
...
```

Três problemas separados, nenhum resolvido pelo trecho:

- **(a) Declaração sem renomeação.** `strview v = {0};` sai como `strview v` (no original sai
  `tv_strview v`), porque o mesmo símbolo do detalhe deixou de ser o do typedef. A declaração agora
  usa o nome da instância, `keel_slice_const_char v`, que `use.type.h` não inclui (medido em
  `/tmp/a3b/nout2`: `keel_slice_const_char v = {0};`). Sem o typedef no `use`, o `#include` de
  `strview.type.h` não é emitido.
- **(b) Cursor escrito cru.** `strview.cursor c` sai literal. No controle sai `keel_slice_cursor c`.
  A ilha do cursor (`strview.cursor`) não é renomeada; não investiguei a causa, e é um ponto aberto.
- **(c) `use.type.h` sem os includes.** Consequência de (a): `use.type.h` só inclui `keel.type.h`.

Conclusão medida: a correção mínima precisa de **dois** símbolos no detalhe ou de um campo novo
(o nome do typedef para a declaração, a instância para o `walk`), e de tratar o cursor (b). Isso é
mais que a linha proposta no cartão.

## 7. Goldens que a correção poderia mudar (não rodados na cópia)

Alteram-se as declarações de tipo alias de instância, e tudo que as usa:

- `085-typedef-of-instance` (`typedef buffer u8 text;`, `typedef slice.slice const u8 view;`);
- `086-c-type-arguments` (`typedef slice const unsigned char bytes;`, `typedef buffer.buffer long long wide;`);
- `092-module-name-collides-with-own-type` (`typedef mybox.box i32 view;`);
- `083-outcome-foreign-typedef`.

`093-walk-cursor-typedef-alias` tem `typedef mybox.cursor mycursor;`, que é alias de struct, não de
instância: pelo trecho proposto (`KT_MODIFIER`) não deveria mudar, mas não rodei para confirmar.

## 8. Riscos e dúvidas (para André)

1. **Pergunta normativa: de quem são os verbos de um walk sobre typedef?** O cartão supõe os verbos
   do typedef (`strview_begin`, definidos em `strview.k`). A spec diz, em `keel-spec.md:1058`, que
   "em modificador, o módulo fornece os verbos do protocolo", e o typedef é transparente
   (`keel-spec.md:850`, comentário em `parser_islands_types.c:65-70`). Pela leitura da spec, os
   verbos são os de `keel.slice`, que é o que o trecho proposto faz. Não decidi isso: é normativo, e
   a decisão é sua (regra do AGENTS.md). Se a resposta for "os do typedef", a correção muda de rumo.
2. **Dois usos do mesmo símbolo.** Ver 6 (a). Uma correção que altere o detalhe muda a renomeação
   de todas as declarações de typedef, em todos os goldens da seção 7.
3. **Cursor cru (6 b)** não entendido; pode ser outro ramo de `isl_declaration` ou da renomeação
   de ilhas de nome (`K_ISLAND_NAME`), e não foi medido.
4. **`e->module` como fallback** (`foreach.c:583-592`): procura só no módulo corrente. Não é
   o problema aqui, mas é o que faz o `walk` recusar em vez de achar o verbo do typedef.
5. **Não testado:** goldens na cópia, `verify.sh`, `test/run.sh`, e a compilação completa do
   `control.k`/`use.k` no original. O repro original não passou em `gcc` porque não chega à emissão.
6. O comando do cartão, sem `-I /tmp/w3`, sai com `source-outside-roots` (exit 1), não com a
   recusa medida. Se o cartão foi medido com outra raiz, o texto do cartão deve dizer qual.

## Arquivos tocados

- Criados: `tools/agents/reports/A3b-walk-typedef-closure.md` (este arquivo).
- Cópia de depuração: `/tmp/a3b/cgen` (com `fprintf` e o trecho de `isl_declaration`). Sondas em
  `/tmp/a3b/probe/{A,C,N}`. Saídas em `/tmp/a3b/{g,gc,full,nout,nout2}`.
- Original: nada alterado por mim. (`git status` mostra outras alterações de outros agentes em
  `CHANGELOG.md`, `keel-*.md` e outros; não são minhas.)
