<!--
   FILE: L1-lexer-em-keel.md
   DESC: o lexer em keel: relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L1 — o lexer em keel: relatório

**Estado: NÃO passou a aceitação.** O trabalho está no working tree, sem commit, e para
antes de qualquer outro passo: o `Makefile` do `cgen` tem uma regra duplicada que impede
o build do repositório (ver "Bloqueio"). O cartão diz que o `Makefile` já estava pronto
para `.k` em `src/engine/`, e isso não é verdade para módulos em subpasta. Não toquei no
`Makefile` (fora do escopo), e não fiz mais nada além do que o cartão pede.

## Bloqueio: `Makefile`, linha 34 (`kgen_c` definido duas vezes)

O `Makefile` define `kgen_c` duas vezes. A primeira (linha 30) faz o nome achatado que o
`cgen` grava (`gen-k/engine/lexer/lexer_peek.c`); a segunda (linha 34, do desenho antigo, de
antes de `f69ef8a2`) a sobrescreve com `gen-k/engine/lexer/peek.c`. Resultado no build:

```
cc1: fatal error: gen-k/engine/lexer/peek.c: Arquivo ou diretório inexistente
```

A linha 34 é `kgen_c := $(patsubst $(SRCDIR)/%.k, $(GENKDIR)/%.c, $(ksources))`. Para
`diag.k` o efeito era invisível (o nome coincide com o achatado). A correção é apagar essa
linha; testei com uma cópia do `Makefile` em `/tmp/l1/Makefile.L1` sem ela, e o build passa
com 0 avisos. Essa cópia só serviu para medir o restante; o repositório continua sem a
correção.

Ponto de atenção à parte: `make` sem `make clean` falha com
`Sem regra para processar o alvo 'src/engine/lexer/lexer_peek.c'`, porque os `obj/*.d` antigos
(do build de HEAD) listam o `.c` antigo. `verify.sh` faz `make clean`, então não afeta a
aceitação; só o build incremental.

## O que mudou (file por arquivo)

Os módulos (`src/engine/`, raiz única; o `cgen` usado como estágio 0 é o 0.5.0 de
`~/.local/bin/cgen`):

- `lexer/lexer.h` → `lexer/lexer_types.h` (`git mv`): só tipos (`KToken`, `TKPpKind`,
  `KLexer`, `KGroupKind`, `KGroupDepth`, `K_GROUP_DEPTH_MAX`) e os includes. Guarda de
  inclusão renomeada para `CGEN_ENGINE_LEXER_TYPES_H`.
- `lexer/lexer.h`: novo, a fachada do cartão (inclui `lexer_types.h` e os cinco cabeçalhos
  gerados; declara `k_parser_keel` com o comentário original).
- `lexer/lexer_peek.c` → `lexer/peek.k` (`git mv`): módulo `lexer.peek`, `pub splice_width`, `pub at`.
- `lexer/lexer_scan_directive.c` → `lexer/scan.k` (`git mv`), fundido com os outros cinco
  `lexer_scan_*.c` e `lexer_skip_trivia.c` (removidos com `git rm`): módulo `lexer.scan`,
  `pub directive`, `identifier`, `number`, `quoted`, `punct`, `skip_trivia`.
- `lexer/token_predicates_words.c` → `token.k` (`git mv`), fundido com
  `token_predicates_shape.c` (removido); recebeu `is_plain_else` (de `group_depth.c`) e
  `is_keel_word` com a tabela `k_contextual_words` (de `lexer.c`).
- `lexer/group_depth.c` → `group_depth.k` (`git mv`, saiu de `lexer/`).
- `lexer/lexer.c` → `lexer.k` (`git mv`, saiu de `lexer/`).
- 51 arquivos de chamadas em `src/**/*.c|h` e `test/cgen/**/*.c|sh|py`: renomeados pela
  tabela do cartão com `\b` (`sed -f`). Nenhum `k_lexer_*`, `k_group_depth_*` ou nome da tabela
  sobrou em `src` e `test/cgen` (confirmado por `grep`). `k_token_role` e `k_token_is_qual_c`
  ficaram.
- `bootstrap/`: renovado com `make -f /tmp/l1/Makefile.L1 -C tools/cgen bootstrap` (a mesma
  receita do `Makefile`); `sh test/cgen/bootstrap.sh` → `6 modules, bootstrap/ is current`.

Linhas de C antes e de `.k` depois, por módulo (aproximadas nas somas):

| Módulo | C antes (HEAD) | `.k` depois |
| :-- | --: | --: |
| `lexer.peek` (`peek.k`) | 39 | 38 |
| `lexer.scan` (`scan.k`) | 432 (seis arquivos) | 415 |
| `token` (`token.k`) | 156 (dois predicados) + 11 (`plain_else`) + 27 (`is_keel_word`) | 169 |
| `group_depth` | 65 | 57 |
| `lexer` (`lexer.k`) | 188 | 175 |
| cabeçalhos | `lexer.h` 101 | `lexer_types.h` 56 + `lexer.h` 20 |

Total: 880 linhas de C de `.c` antes, 854 de `.k` depois, mais os cabeçalhos.

## Verificação (o que foi rodado, e com qual `Makefile`)

Com o `Makefile` do repositório, nada passa do `make` (ver Bloqueio). Com a cópia
`/tmp/l1/Makefile.L1` (só sem a linha 34), e a mesma receita de `verify.sh` (cópia em
`/tmp/l1/verify-tmp.sh`):

- build: `ok build (0 warnings, baseline 0)`.
- `make check`: só três linhas que não são `ok`. `bootstrap` (estava velho antes da
  renovação; agora está atual). `lex_dump` e `parse_dump/ilha` falham com
  `cc1: fatal error: gen-k/engine/lexer/peek.c` porque esses testes chamam `make -C tools/cgen`
  com o `Makefile` do repositório. Não consigo confirmar que passam sem a correção.
- comportamento: o retrato de `/tmp/keel-snap-L1` (228 fontes) confere byte a byte com o
  `cgen` novo (`diff -r` com saída vazia).
- `golden/run.sh`: `202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip`.
- `sh tools/agents/verify.sh compare /tmp/keel-snap-L1` não imprime `ALL OK` com o
  `Makefile` do repositório: falha em `make -C tools/cgen clean` (build). É o bloqueio.

## Dificuldades com o `cgen` ao escrever os `.k`

1. **`implementation-limit`**: `cgen: error: lexer/scan.k: the emitter does not cover this
   module's constructions yet [implementation-limit]`. Causa: uma tabela `static` cujo tipo do
   elemento é um `struct` escrito inline (`static const struct { const char *word; TKPpKind kind; }
   k_pp_words[] = {...}`). A mensagem não diz o construto nem a linha; achei por bisseção em um
   módulo de teste. **Contorno:** `typedef struct {...} KPpWord;` e
   `static const KPpWord k_pp_words[]`, com `/* WORKAROUND */` no código. Repro mínimo: uma
   função `static` com esse vetor, só isso. (Achado para o `cgen`: mensagem sem localização.)

2. **`static-without-visibility`** (aviso, 14 ocorrências): `static` numa função de módulo
   pede `priv` ou `pub`. O cartão manda manter `static`; o aviso quebra a linha de base de 0
   avisos da aceitação. **Feito:** `static` de função → `priv` (a visibilidade é de keel; o C
   gerado sai como `static`, com o prefixo do módulo: `lexer_is_letter`). Tabelas e variáveis
   `static` continuam `static`, sem aviso. (Dúvida para o cartão: ele dizia "ficam `static`".)

3. **`keel-name-shadowed`** (aviso): `token` é o nome do módulo `token`, e uma variável local
   `KToken token` em `lexer.k` (função `next`) o sombreava. **Feito:** local renomeado para
   `tok`. O aviso não pedia isso como erro, mas a linha de base é zero.

4. **Sombreamento em C, não diagnosticado pelo `cgen`**: em `peek.k` a variável local
   `size_t splice_width = splice_width(source, current);` (antes `k_lexer_splice_width` não
   colidia). O `cgen` não avisa: é um erro de C de quem renomeou. Vi antes de compilar; foi
   renomeado para `step`. (Lição: remover o prefixo cria colisão entre local e função.)

5. **Dependência de `import`**: `lexer.k` precisa de `import diag;` (para `diag.emit` e
   `diag.text`), que o cartão não lista. Acrescentei.

6. **Forma aceita sem problema**: as chamadas qualificadas no corpo (`lexer.peek.at(...)`,
   `token.spelled(...)`, `diag.emit(...)`, `lexer.scan.skip_trivia(...)`) foram geradas como
   `lexer_peek_at(...)`, `token_spelled(...)`, `diag_emit(...)`, `lexer_scan_skip_trivia(...)`
   (conferido em `gen-k/engine/lexer.c`). Os nomes das funções `pub` saem como o cartão pede.

## Dúvidas e incoerências do cartão (para o orquestrador decidir)

- **`Makefile`**: "já está pronto" é falso (ver Bloqueio). Pede-se a remoção da linha 34,
  ou a correção do alvo para o nome achatado.
- **`check_define` em `lexer.k`**: o laço sobre `k_contextual_words` precisava da tabela, que
  o cartão manda para `token.k`. Troquei o laço por `token.is_keel_word(name)`; o resultado é o
  mesmo (o laço emitia e saía no primeiro acerto; a chamada emite uma vez no mesmo caso).
- **`KPpWord`**: a tabela de `scan.k` ficou com o `typedef` local (ver 1), não em
  `lexer_types.h`. Se preferir o tipo no cabeçalho, é trivial mudar.
- **`static` → `priv`** (ver 2): desvio do cartão, forçado pelo aviso.
- **`group_depth.c`**: o cartão o lista em `engine/group_depth.k`, mas o arquivo estava em
  `lexer/`. Movi para `engine/` (é o que o cartão pede).
- **`bootstrap/`** foi renovado com a receita do `Makefile` de cópia, porque o do repositório
  não compila (ver Bloqueio).

## Não feito

- `make -C tools/cgen` com o `Makefile` do repositório: bloqueado pela linha 34.
- `verify.sh compare` (`ALL OK`): bloqueado pelo mesmo motivo.
- Commit e push: não feitos (o cartão proíbe).
- A suíte completa do `make check` depois de `bootstrap`: só se confirma com a correção.
