<!--
   FILE: L10-ilhas-do-parser.md
   DESC: as ilhas do parser em keel, num módulo só (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L10 — as ilhas do parser em keel, num módulo só (nível 1)

A última parte densa do motor. **Leia antes**: os relatórios `tools/agents/reports/L1` a `L9`
(sobretudo L6, L7 e L9: ciclos, `priv`, nomes sombreados, macros e tipos locais), o cartão
`L4-emissor-nucleo.md` (cabeçalhos em fachada) e os módulos já portados. O "retrato" é o
`/tmp/keel-snap-L10`, já tirado.

## Por que um módulo só

Os seis arquivos `parser_islands*.c` (6 900 linhas) são um nó: o grafo de chamadas entre eles
tem ciclos em quase todos os pares (`parser_islands.c` é a base, chamada ~2 000 vezes pelos
outros, e chama de volta `flow`, `types`, `closure`, `checks`). O `cgen` recusa `import` em ciclo,
então **nenhuma divisão em módulos funciona sem redesenho** — e redesenhar é o nível 2. Nesta
tarefa os seis viram **um módulo**, `parser.islands`, e o único que a fora enxerga são duas
funções. A divisão em camadas fica registrada como dívida no relatório.

## Objetivo

Portar, **sem mudar o comportamento**:

| Arquivos hoje (`engine/parser/`) | vira | módulo |
| :-- | :-- | :-- |
| `parser_islands.c` (1354), `parser_islands_types.c` (1999), `parser_islands_flow.c` (1608), `parser_islands_closure.c` (827), `parser_islands_checks.c` (755), `parser_islands_index.c` (373) | `islands.k` | `parser.islands` |

e `parser_islands_internal.h` (344, os tipos e as macros compartilhadas, os protótipos
internos) → `islands_internal.h` só com tipos e macros; os protótipos das funções que passam
a ser do módulo saem.

## Nomes

- Só duas funções públicas: `k_collect_islands` → `collect` (C `parser_islands_collect`) e
  `k_collect_instance_islands` → `collect_instance` (C `parser_islands_collect_instance`). As
  chamadas em `tool/tool.c` e `tool/stop_gen.c` mudam, e o comentário em `emit/uses.k`.
- `engine/islands.h` é a interface: o tipo `KIslandInstance` vai para `engine/islands_types.h`
  e `islands.h` vira fachada (inclui `islands_types.h` e o cabeçalho gerado
  `engine/parser/parser_islands.h`), como `emit.h` no L9.
- **Todo o resto** (as ~150 funções `isl_*`, `kt_*`, etc.) vira `priv`; o nome C gerado leva
  o prefixo do módulo (`parser_islands_isl_find_local`) e é `static`. Nenhuma função `isl_*`
  é chamada fora desses seis arquivos (confira com `grep`).
- **Colisão de nomes ao fundir**: funções, variáveis e tipos `static` de arquivos diferentes
  podem ter o mesmo nome (`named`, `append`, tabelas). Quando houver, renomeie o de **menor**
  uso com sufixo do arquivo de origem (`_flow`, `_types`...) e registre.

## Método (use scripts; não leia as 6 900 linhas de uma vez)

1. Escreva um script (Python) que gera `islands.k`: cabeçalho (`module parser.islands;`,
   `import_c "engine/parser/islands_internal.h";`, os `import_c <...>` que os `.c` usam, e
   `import` dos módulos keel só se o corpo os chamar por forma keel; chamadas pelos nomes C
   já renomeados — `token_is_ident`, `parser_scan_...` — passam como C), depois o corpo dos seis
   arquivos concatenados (sem os `#include`), com `static` de função → `priv`, funções não
   `static` → `priv` (menos as duas públicas), tabelas/variáveis `static` ficam `static`.
2. **Declaração antes do uso**: em C um `static` usado antes de definido precisa de protótipo.
   Os protótipos de `parser_islands_internal.h` e os protótipos `static` do começo de cada `.c`
   viram **rascunhos** (`priv T f(...);`, sem corpo, spec §4.1) no começo do módulo, na ordem em
   que apareciam. Se o `cgen` recusar algum, escreva o repro.
3. Compile (`make -C tools/cgen 2>&1 | grep -E "error|warning:"`) e corrija um erro por vez:
   `keel-name-shadowed` (renomeie o local), `reserved-name`, `duplicate-verb-arity` (duas funções
   iguais), colisão de nomes ao fundir. O C de `gen-k/engine/parser/parser_islands.c` é o que o
   `cc` compila: leia os erros dele.
4. Ajuste `islands.h`, as chamadas, o `README.md` do `engine/` (as linhas que citam os seis
   arquivos), `make -C tools/cgen bootstrap`, `sh test/cgen/bootstrap.sh`.

## Arquivos

Pode criar, mover (`git mv`), editar e apagar só isto: os seis `.c`, `parser_islands_internal.h`
(→ `islands_internal.h`), `engine/islands.h` (→ `islands_types.h` + fachada), as chamadas de
`k_collect_islands` e `k_collect_instance_islands` em `tool/` e nos comentários, o README do
`engine/`, `tools/cgen/bootstrap/` (só por `make bootstrap`), o relatório. Não toque em
normativos, `golden/`, `Makefile`, `.gitignore`; não faça commit.

## Aceitação

- `sh tools/agents/verify.sh compare /tmp/keel-snap-L10` termina com `ALL OK` (espere o verify
  terminar antes de reportar); `sh test/cgen/bootstrap.sh` → `bootstrap/ is current`.
- `ls tools/cgen/src/engine/parser/*.c` não encontra nada; `ls tools/cgen/src/engine/parser/`
  mostra `.k` e `.h`.
- Nenhum `k_collect_islands`/`k_collect_instance_islands` em `tools/cgen/src` e `test/cgen`.

## Relatório (`tools/agents/reports/L10-ilhas-do-parser.md`, em pt-BR)

O script usado (cole), a lista de colisões renomeadas, a lista de rascunhos (quantos), cada
dificuldade com o `cgen` (mensagem, o que tentou, o que funcionou), tempo de `make` antes e
depois, linhas do `.k`. **Se uma forma recusada pelo `cgen` parecer bug dele, escreva o repro
mínimo.** Se o merge em um módulo for inviável (por exemplo, o `cgen` demora demais ou recusa
o módulo grande), pare num estado verde (o commit atual) e **descreva a medida e o limite**;
não tente divisão em módulos com ciclo.
