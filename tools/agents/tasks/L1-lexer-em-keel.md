<!--
   FILE: L1-lexer-em-keel.md
   DESC: o lexer em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L1 — o lexer em keel (nível 1)

Fase 1 do plano `design/cgen-em-keel.md`. O piloto (`diag.k`) já está feito e é o
modelo: leia `tools/cgen/src/engine/diag.k`, `diag_types.h` e o `Makefile` de
`tools/cgen` (alvo `kgen`, carimbo `gen-k/.stamp`) antes de começar. Leia também
a seção "Fase 1 — o piloto" de `design/cgen-em-keel-logbook.md`: as dificuldades
dela voltam aqui.

## Objetivo

Trocar os 11 `.c` de `tools/cgen/src/engine/lexer/` por módulos keel, **sem mudar o
comportamento**: o `cgen` continua o mesmo programa, e o oráculo é a suíte e o
`golden/` que já existem. É nível 1 (plano §5): o corpo das funções continua C; muda
o cabeçalho (`module`, `import`, `import_c`, `pub`), os nomes, e as chamadas entre
módulos keel, que passam a ser escritas à moda keel.

## Arquivos

Pode criar, mover (`git mv`, para guardar o histórico), editar e apagar só isto:

- `tools/cgen/src/engine/lexer/*` (os `.c`, o `lexer.h` e os `.k` novos)
- `tools/cgen/src/engine/token.k`, `tools/cgen/src/engine/group_depth.k`,
  `tools/cgen/src/engine/lexer.k` (novos)
- as **chamadas** das funções renomeadas (tabela abaixo) em
  `tools/cgen/src/**/*.c|h`, `test/cgen/**/*.c|sh|py`
- `tools/cgen/bootstrap/` (só por `make -C tools/cgen bootstrap`, nunca à mão)
- `tools/agents/reports/L1-lexer-em-keel.md` (o relatório)

Não toque em normativos, em `golden/`, em `Makefile`, em `.gitignore`, nem faça commit.
O `Makefile` já está pronto para qualquer `.k` novo em `src/engine/`.

## Contrato

### Os módulos

A raiz dos módulos é `src/engine` (um `.k` não pode estar sob duas raízes `-I`). O
nome do módulo é o caminho pontuado, e o nome C de cada função `pub` é
*módulo pontuado com `_` + `_` + nome*.

| Arquivo novo | Módulo | De onde vem | Funções `pub` (nome keel → nome C) |
| :-- | :-- | :-- | :-- |
| `engine/lexer/peek.k` | `lexer.peek` | `lexer_peek.c` | `splice_width` → `lexer_peek_splice_width` (era `k_lexer_splice_width`), `at` → `lexer_peek_at` (era `k_lexer_peek_at`) |
| `engine/lexer/scan.k` | `lexer.scan` | os seis `lexer_scan_*.c` e `lexer_skip_trivia.c`, **fundidos** | `directive`, `identifier`, `number`, `quoted`, `punct`, `skip_trivia` → `lexer_scan_directive`, `lexer_scan_identifier`, `lexer_scan_number`, `lexer_scan_quoted`, `lexer_scan_punct`, `lexer_scan_skip_trivia` (eram `k_lexer_scan_*` e `k_lexer_skip_trivia`) |
| `engine/token.k` | `token` | `token_predicates_shape.c` e `token_predicates_words.c`, **fundidos**; mais `k_token_is_plain_else` (de `group_depth.c`) e `k_token_is_keel_word` (de `lexer.c`, com a tabela `k_contextual_words`) | `is_ident`, `is_c_word`, `is_ident_named`, `is_c_word_named`, `is_number`, `is_string`, `is_char`, `is_punct`, `is_dots`, `is_inclusive_dots`, `is_plain_else`, `is_keel_word`, `spelled`, `starts_with` → `token_<nome>` (eram `k_token_<nome>`) |
| `engine/group_depth.k` | `group_depth` | `group_depth.c` | `init`, `feed` → `group_depth_init`, `group_depth_feed` (eram `k_group_depth_init`, `k_group_depth_feed`) |
| `engine/lexer.k` | `lexer` | `lexer.c` (sem o que foi para `token`) | `init`, `next` → `lexer_init`, `lexer_next` (eram `k_lexer_init`, `k_lexer_next`) |

Dependências entre eles (sem ciclo; o `cgen` recusa ciclo de `import`):
`lexer.peek` ← `token`, `lexer.scan`, `lexer`; `token` ← `group_depth`, `lexer`;
`lexer.scan` ← `lexer`.

### Cabeçalhos

- `engine/lexer/lexer.h` passa a ser **fachada**. Os tipos (`KToken`, `TKPpKind`,
  `KLexer`, `KGroupKind`, `KGroupDepth`, `K_GROUP_DEPTH_MAX`) vão, com os
  `#include` deles, para `engine/lexer/lexer_types.h` (`git mv lexer.h
  lexer_types.h`, e tire os protótipos de tudo o que virou módulo keel). O novo
  `lexer.h` só inclui `lexer_types.h` e os cabeçalhos **gerados** dos cinco módulos,
  e declara o que continua em C (`k_parser_keel`):

```c
#ifndef CGEN_ENGINE_LEXER_H
#define CGEN_ENGINE_LEXER_H
#include "engine/lexer/lexer_types.h"
#include "engine/lexer.h"              /* generated: module lexer */
#include "engine/lexer/lexer_peek.h"   /* generated: module lexer.peek */
#include "engine/lexer/lexer_scan.h"   /* generated: module lexer.scan */
#include "engine/token.h"              /* generated: module token */
#include "engine/group_depth.h"        /* generated: module group_depth */
size_t k_parser_keel(keel_slice_char input, keel_slice_char output, KDiagnosticSink *diagnostics);
#endif
```

  (`k_parser_keel` fica com o comentário que tinha.) Os `.c` e `.h` do resto do
  `cgen` continuam incluindo `engine/lexer/lexer.h` e não mudam de include.
- Em cada `.k`, os tipos entram por `import_c "engine/lexer/lexer_types.h";` (e
  `import_c <string.h>;` etc., como o `diag.k`). Nunca `import_c` do `lexer.h`
  fachada: seria ciclo de inclusão.

### Dentro dos `.k`

- Funções auxiliares e tabelas `static` ficam `static`, como estão. Uma `static` com o
  mesmo nome de uma função `pub` colide (os dois viram o mesmo nome C): renomeie a
  `static`.
- Chamada entre módulos keel: `import lexer.peek;` e `lexer.peek.at(source, pos, &w)`
  (o gerado é `lexer_peek_at(...)`). Chamada a uma função `pub` do próprio módulo:
  pelo nome, `at(...)`. Confira no C gerado (`tools/cgen/gen-k/engine/...`) que cada
  chamada saiu como o nome C da tabela.
- Se o `cgen` recusar uma forma que devia aceitar, ou gerar C errado, **não contorne em
  silêncio**: escreva o repro mínimo no relatório (é um achado do porte), use o
  contorno mais simples que funcione (por exemplo `import_c "engine/lexer/lexer_peek.h"`
  e a chamada em C pelo nome C), e deixe um comentário `/* WORKAROUND: <achado> */`.

### Renomear as chamadas fora dos módulos

Use `\b` nos `sed` (`k_token_is_c_word` é prefixo de `k_token_is_c_word_named`).
Só os nomes desta lista; **não** `k_token_role`, `k_token_is_qual_c` etc., que não
são do lexer:

```
k_lexer_init→lexer_init            k_lexer_next→lexer_next
k_lexer_peek_at→lexer_peek_at      k_lexer_splice_width→lexer_peek_splice_width
k_lexer_scan_directive→lexer_scan_directive    k_lexer_scan_identifier→lexer_scan_identifier
k_lexer_scan_number→lexer_scan_number          k_lexer_scan_quoted→lexer_scan_quoted
k_lexer_scan_punct→lexer_scan_punct            k_lexer_skip_trivia→lexer_scan_skip_trivia
k_group_depth_init→group_depth_init            k_group_depth_feed→group_depth_feed
k_token_{is_ident,is_c_word,is_ident_named,is_c_word_named,is_number,is_string,is_char,
         is_punct,is_dots,is_inclusive_dots,is_plain_else,is_keel_word,spelled,
         starts_with}→token_{o mesmo nome}
```

Onde: `tools/cgen/src`, `test/cgen`, e confira com `grep -rn "k_lexer_\|k_group_depth\|k_token_"`
que não sobrou nenhum desses nomes (exceto `k_token_role` e `k_token_is_qual_c`).

## Passos sugeridos

1. Leia o piloto. `git mv` cada `.c` para o `.k` do destino (os fundidos: `git mv` do
   maior e acrescente o resto), e converta um módulo por vez, na ordem de dependência:
   `lexer.peek`, `token`, `lexer.scan`, `group_depth`, `lexer`.
2. Depois de cada módulo: `make -C tools/cgen 2>&1 | grep -E "error|warning:"` deve ficar
   vazio. Para olhar o C gerado: `tools/cgen/gen-k/engine/`.
3. Renomeie as chamadas externas e ajuste o `lexer.h`.
4. `make -C tools/cgen bootstrap`, depois `sh test/cgen/bootstrap.sh` (deve dizer que
   o bootstrap está atual).
5. `sh tools/agents/verify.sh compare /tmp/keel-snap-L1` (o retrato do comportamento já foi tirado, antes de qualquer edição; é um refactor).

## Aceitação

- `sh tools/agents/verify.sh compare /tmp/keel-snap-L1` termina com `ALL OK` (o build sem
  aviso novo; `make check`; `golden/run.sh`; comportamento idêntico ao retrato).
- `sh test/cgen/bootstrap.sh` → `... bootstrap/ is current`.
- `ls tools/cgen/src/engine/lexer/*.c` vazio; `ls tools/cgen/src/engine/lexer/` só com
  `lexer.h`, `lexer_types.h`, `peek.k`, `scan.k`.
- Nenhum `k_lexer_*`, `k_group_depth_*` ou `k_token_<da tabela>` em `tools/cgen/src` e
  `test/cgen`.

## Relatório (`tools/agents/reports/L1-lexer-em-keel.md`, em pt-BR)

- o que mudou, arquivo por arquivo; linhas de C antes e de `.k` depois por módulo;
- a saída final de `verify.sh` e de `bootstrap.sh`;
- **cada dificuldade com o `cgen` ao escrever os `.k`**: mensagem de erro, o que você
  tentou, o que funcionou (é o material do diário de bordo);
- toda incoerência entre este cartão, o código e a spec, e todo ponto em aberto.
