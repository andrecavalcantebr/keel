<!--
   FILE: A3b-walk-typedef-closure.md
   DESC: causa 2 do achado 3 (walk sobre typedef importado): auditoria
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# A3b — causa 2 do achado 3 (walk sobre typedef importado): auditoria

## Objetivo

Achar **onde e por que** o cgen dá `implementation-limit` neste repro, e
propor a correção mínima. **Auditoria: não edita nada em `tools/cgen/src`,
nem normativo, nem golden.** O resultado é um relatório com a causa
confirmada (ou refutada), o diff proposto em texto e o teste feito numa cópia.

## Repro

Cópias em `/tmp/w3/` e em `../keel_libs/Achados/str/walk_typedef/` (mesmos
três arquivos: `strview.k`, `use.k`, `control.k`).

- `strview.k` (módulo `strview`):
  `pub typedef slice.slice const char strview;`, `pub typedef slice.cursor cursor;`
  e os verbos `begin`, `has_next`, `next` sobre `strview`
  (`parent strview v` / `cursor *c`), cada um delegando a `slice.*` sobre
  `slice.slice const char base = v;`.
- `use.k` (módulo `use`): `import strview types;` e
  `walk (const char *p, strview.cursor c : v) { (void)p; }` com `strview v = {0};`.
- `control.k` (módulo `control`): o mesmo `walk`, mas sobre
  `slice.slice const char v`, sem typedef. **Compila**: é o controle.

Comando, da raiz do repo (o `--base-dir` precisa ser absoluto quando a
execução não é da raiz):

```
tools/cgen/cgen --base-dir /home/andre/code/cprojects/keel/base --stop-after=gen --dest-dir /tmp/a3b/g /tmp/w3/use.k
```

Medido em 2026-11-27 (exit 2):

```
/tmp/w3/use.k:2:1: info: `types` brings from `strview`, unqualified: strview, cursor [injected-names]
cgen: error: use.k: the emitter does not cover this module's constructions yet [implementation-limit]
```

O `control.k` com o mesmo comando (`--dest-dir` trocado) sai com exit 0 e
gera `control.c`, `control.h`, `control.type.h`, `keel.h` e `keel.type.h`.

A mensagem sem `file:line` vem de `tools/cgen/src/tool/stop_gen.c:99`
(`report_refused(..., "this module's constructions", &site)`), com
`site` vazio: a recusa não traz o ponto. Descobrir o ponto é parte da tarefa.

## Arquivos

- Criar: `tools/agents/reports/A3b-walk-typedef-closure.md` (pt-BR).
- Criar, se quiser: programas e cópias em `/tmp/a3b/`.
- Só leitura em todo o resto. Não edite `tools/cgen/src`, normativos nem
  golden. Não commite, não faça push.
- Para depurar, faça **cópia** da árvore de código do cgen e trabalhe só nela:
  `cp -r tools/cgen /tmp/a3b/cgen` e, nessa cópia, `make -C /tmp/a3b/cgen`
  (ou o alvo que o `Makefile` de `tools/cgen` usa). `fprintf(stderr, ...)`
  temporário só na cópia. Nunca no original.
- Não rode `tools/agents/verify.sh` (ele faz `make clean` na árvore).

## Contrato

O que está no código hoje, com `file:line` medido. Confira cada trecho
antes de confiar nele: os números de linha são desta data.

1. **Coleta de instâncias por texto**, `tools/cgen/src/engine/instances.c:83`
   (`k_collect_instances`). Para cada token identificador, chama
   `k_scan_known_type_checked` e **só aceita** o que der
   `spec.kind == K_SPEC_MODIFIER` (`instances.c:103`):

   ```c
   if(!k_scan_known_type_checked(&lexer,first,a->symbols,&spec,&too_deep,&next,&pp)||spec.kind!=K_SPEC_MODIFIER) {
   ```

   Um nome que é `typedef` de instância (`strview`) cai como `K_SPEC_NAMED_TYPE`
   e é descartado aqui. A instância só entra por seu nome expandido, se ele
   aparecer no texto.

2. **Resolução de typedef de instância**,
   `tools/cgen/src/engine/parser/parser_islands_types.c:71`
   (`isl_kt_from_text_depth`). Um nome cujo símbolo é `K_SYM_TYPE` com
   `alias.len` é trocado pela instância do alias, escrita no módulo que
   declara o typedef (`parser_islands_types.c:113-117`):

   ```c
   if (s && s->kind == K_SYM_TYPE && s->alias.len && depth < 4) {
       const KSymbolTable *home = s->origin && s->origin->ast ? s->origin->ast->symbols : symbols;
       int al = isl_kt_from_text_depth(c, home, s->alias, depth + 1);
       if (al >= 0 && isl_kt(c, al)->kind != KT_NONE) return al;
   }
   ```

   Consequência a verificar: o tipo devolvido é a instância `keel.slice`
   (`module` = `keel.slice`), e não o typedef `strview` (`module` = `strview`).

3. **Resolução do verbo da chamada**, `parser_islands_types.c:625`
   (`callee_at`). Para uma chamada `verbo(x, ...)` sem qualificador, o
   módulo onde se procura o verbo vem do tipo do primeiro argumento
   (`parser_islands_types.c:651-656`):

   ```c
   int t = isl_type_of(c, first);
   if (t >= 0 && isl_kt(c, t)->kind == KT_MODIFIER && isl_kt(c, t)->module) {
       const KAst *home = isl_ast_of(c, isl_kt(c, t)->module);
       if (isl_find_verb(home, name, SIZE_MAX).found) {
   ```

   O `walk` sobre `v` procura `begin` em `isl_kt(c,t)->module`. Pela
   hipótese 2, esse módulo é `keel.slice`, e não `strview`. Confirme ou
   refute.

4. **Registro da semente (closure)**: `parser_islands_types.c:1139` e `:1171`
   recusam a instância quando `isl_kt(c, inst)->module != module`, e
   `isl_record_seed` (`parser_islands.c:746`) só então grava a instância da
   chamada. Se a hipótese 3 estiver certa, a semente de `keel.slice` pode
   entrar no closure do arquivo e não a de `strview`; o emissor não acha o
   verbo do typedef.

5. **Emissor do walk**, `tools/cgen/src/engine/emit/foreach.c:573`
   (`verb_symbol`). Procura `<instância>_<verbo>` no `closure` (com
   `K_CLOSURE_INSTANCE`, `foreach.c:576-580`) e, se não achar, a função do
   próprio módulo com esse nome (`foreach.c:583-592`). Se nenhuma acha,
   devolve `false` (fim da função), e `walk` (`foreach.c:662-664`) marca
   `e->ok = false`. Essa é a recusa que chega a `stop_gen.c:99`.

6. **Golden vizinho que já passa**: `golden/cases/093-walk-cursor-typedef-alias/`
   (`cursoralias.k` com `pub typedef mybox.cursor mycursor;`). Ele é typedef
   do **cursor**, não do container. O container ali é `mybox.box` direto. Os
   casos 085 (`typedef-of-instance`) e 086 (`c-type-arguments`) usam typedef
   de buffer; leia-os para ver se algum usa typedef **de container** como
   este (`strview` sobre `slice.slice const char`).

### Hipóteses (confirmar ou refutar, nesta ordem)

- **H1**: o `walk` falha porque o verbo é procurado no módulo da instância
  (`keel.slice`, por `parser_islands_types.c:113-117` e `:651-656`), e não no
  módulo do typedef (`strview`), que é quem declara `begin/has_next/next`.
- **H2**: a instância `keel.slice const char` nunca entra no `closure` de
  `use.k`, porque `k_collect_instances` (`instances.c:103`) descarta nome de
  typedef. (Hipótese original do cartão; pode ser verdadeira e insuficiente.)
- Se nenhuma das duas, a causa é outra: diga qual, com `file:line`.

## Passos sugeridos

1. Leia `AGENTS.md` e `keel-c-backend.md` (o que o `walk` deve emitir sobre
   um container de typedef: verbos do typedef, não os de `keel.slice`).
2. Rode o repro (comando acima) e o controle. Confirme a saída exata.
3. Faça a cópia de depuração e ponha um `fprintf(stderr, ...)` em
   `foreach.c` (em `verb_symbol` e na recusa do `walk`) e em
   `parser_islands_types.c:651-656`. Descubra o `file:line` real da recusa
   e os valores de `module` e de `sym`.
4. Responda H1 e H2 com saída medida. Não escreva causa sem medir.
5. Proponha a correção mínima: arquivo, função, trecho em texto, e quais
   goldens existentes poderiam mudar (liste-os e explique por quê).
6. Se for possível, aplique a correção só na cópia e rode de novo o
   repro. Diga se `use.k` compila e se o C emitido chama
   `begin/has_next/next` de `strview`, não os de `keel.slice` direto.
   Compare com a regra do `keel-c-backend.md`. Se não compilar, diga em que
   passo para.

## Aceitação

O relatório `tools/agents/reports/A3b-walk-typedef-closure.md` (pt-BR) traz:

- a causa confirmada com `arquivo:linha`, e o estado de H1 e H2 (confirmada,
  refutada, ou em parte);
- o diff proposto, em texto (sem aplicar no original);
- a saída exata do teste na cópia, ou a razão de não ter testado;
- os goldens que a correção poderia mudar;
- os riscos e as dúvidas. Dúvida ou incoerência entram no relatório como
  pergunta; não chute.

Se a hipótese estiver errada, diga qual é a causa real.

## Relatório

`tools/agents/reports/A3b-walk-typedef-closure.md`. Dúvidas e incoerências
entram ali; não chute.
