<!--
   FILE: cgen-em-keel.md
   DESC: cgen em keel — plano de desenvolvimento
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# cgen em keel — plano de desenvolvimento

**Estado em 2026-12-25:** o item 4 da Fase 0 fechou: o motor é compilado contra a base real
(`base/keel`) e `tools/transform` saiu do repositório
([logbook](cgen-em-keel-logbook.md#item-4--fechado-2026-12-25)). Com isso a Fase 0 está completa.
**Estado em 2026-12-11:** a Fase 1 (porte de nível 1, transliteração) está feita na branch
`0.6.0`: todo o motor e a ferramenta, menos `main.c`, `build_info.c` e `memory.c`, estão em
`.k` (58 módulos), com os dois oráculos e `make asan` verdes e o desempenho dentro da linha de
base; o relato está no logbook. **Estado em 2026-12-10:** a 0.5.0 está publicada; a branch
`0.6.0` fechou a Fase 0 em
C, **menos o item 4** (a base real no lugar do `transform`), cuja sondagem está no
[logbook](cgen-em-keel-logbook.md#item-4--a-base-real-sob-o-cgen-o-que-a-sondagem-mostrou).
As fases e versões abaixo são o plano de 2026-11-25, não um relatório de execução; o
relatório é o logbook. O [ROADMAP §5](../ROADMAP.md#5-o-cgen-em-keel-050-a-100) registra a
varredura crítica do gerador antes do porte; o [mapa de `design/`](README.md) indica o código
atual. A etapa de `foreach`/`walk` da reestruturação já foi concluída em `a6524910`.

> © 2026 Faculdade de Engenharia Elétrica e de Computação, Universidade
> Federal do Amazonas (FEEC/UFAM). Licenciado sob
> [CC BY-SA 4.0](../LICENSE-DOCS.md) ([tradução](../LICENSE-DOCS.pt.md)) —
> plano de desenvolvimento, não contrato normativo; o `cgen` e a Base keel têm
> licença própria, ver [`LICENSE.md`](../LICENSE.md). Escrita e revisão
> tiveram auxílio de Claude Sonnet (Anthropic), sob direção humana.

**Documento de plano, de 2026-11-25.** Diz como o `cgen` passa de C para keel, em
que ordem, com que oráculos e o que ainda está em aberto. Não acrescenta regra de
linguagem nem de conteúdo. O resumo de versões está em [`ROADMAP.md`](../ROADMAP.md)
§5; o desenho do `cgen` como ele é hoje, em [`cgen-tool.md`](cgen-tool.md) e nos
quatro documentos que ele cita. As decisões que dependem do André vêm marcadas
**[D*n*]** e listadas na §9.

---

## 1. O que se quer, e o que não se quer

**Quer-se** que o `cgen` seja um programa keel: `src/engine/` e `src/tool/`
escritos em `.k`, compilados pelo próprio `cgen`, com C só onde C é o assunto
(ilhas de C num mar de keel, a mesma proporção do README, de ponta-cabeça). Isso
vale por duas razões, e as duas contam como critério de sucesso:

1. **A maior aplicação de teste da linguagem.** São cerca de 22 mil linhas de C
   hoje (§3). Ninguém acha tão bem os defeitos do `cgen` e da spec quanto um
   programa de verdade que depende deles para compilar a si mesmo.
2. **A prova do uso incremental.** Um projeto que mistura keel e C, em que cada
   módulo migra sem parar o resto, é a promessa de adoção do README. O `cgen`
   é o primeiro projeto a cumpri-la, na frente de todos.

**Não se quer**
- Mudar a linguagem. Ela está fechada, salvo bug ou erro de spec. O que o port
  tropeçar volta como relatório (`achados/README.md`), com repro mínimo, e não
  como pedido de construção.
- Que o C do `cgen` seja igual ao de antes, nem entre estágios. Keel escrito do
  jeito de keel pode gerar um C diferente do que já está escrito, até porque há
  construções keel que são mais simples de usar e geram um C "mais complexo";
  exigir o contrário seria exigir que o port imitasse o original.
  O oráculo é o que o `cgen` **produz**: compilando o `golden/`, cada estágio
  gera exatamente o `expected/` escrito à mão, nos dois perfis (§6).
- Reescrever por reescrever. O port de um módulo só vale se o módulo fica igual
  ou melhor de ler, de testar e de depurar; a regra de cada passo está na §5.
- Um teto de desempenho que trava o port sem informar. Keel não deveria piorar
  o desempenho — ao contrário, tende a favorecer vetorização —, mas isso não é
  medido ainda. O critério é medir e alarmar, não bloquear (§6.4).

## 2. Pré-requisitos

1. **`coll` e `str` fechadas** (`matrix` e `tensor` não entram; não há uso
   delas no `cgen`). De `str`: `strbuf` e `strview`, com comparação contra
   literal C sem `strlen` por chamada (lacuna de hoje), `split` iterável além
   de `split_first`, e um `join_path` pequeno para o `tool/`. De `coll`: um
   `map` de hash com chave `strview` (substitui a tabela de símbolos linear,
   ROADMAP §5 "Medido e adiado") e ordenação por comparador (o motor usa
   `qsort` em `tool/run_cc.c`, e `coll` não lista `sort` hoje). O inventário
   completo do que o motor usa está na §4; o André dispara o trabalho nas
   bibliotecas antes de começar a Fase 1.
2. **A 0.4.1 como estágio 0.** É o último `cgen` só em C, e fica à mão (§7).
3. **A casa arrumada** (Fase 0, §4): S2, Q9, a divisão do `stop_gen.c`, o resto dos
   achados baratos.
4. **O `golden/` e a suíte `test/cgen/` verdes**, mais o alvo `asan`. É o que
   decide se um módulo portado está certo; um oráculo de tarefa nunca é capturado
   da ferramenta.

## 3. O que há para portar

Números de 2026-11-25 (`wc -l` em `tools/cgen/src`):

| Parte | Arquivos | Linhas | Natureza |
| :-- | :-: | --: | :-- |
| `engine/lexer/` | 11 | 886 | varredura de caracteres, predicados de token |
| `engine/` (`ast`, `names`, `instances`, `diag`) | 4 | 824 | tabelas do AST, nomes, instâncias; `diag` inclui `diag_messages.def` |
| `engine/parser/` | 13 | 7 984 | declarações (≈1 500), e as ilhas (≈5 500: `types`, `flow`, `closure`, `checks`, `index`) |
| `engine/emit/` | 33 | 10 174 | emissor: texto, edições por linha, construções (`foreach`, `defer`, `match`, `parallel`…) |
| `tool/` | 15 | 2 246 | CLI, arquivos, `cc`, `--stop-after`; `stop_gen.c` sozinho tem 721 |
| **Total** | **76** | **≈22 100** | |

A costura é a que já existe e o `make boundary` fiscaliza: `engine/` não abre
arquivo, não escreve, não sai; `tool/` faz tudo isso. O port segue a costura de
dentro para fora, porque cada camada de dentro não depende da de fora.

## 4. Fases

Cada fase fecha com a suíte, o `golden/` e o `asan` verdes, um commit por módulo e
o registro do que o port revelou. Os números de versão são a proposta da §8.

### Fase 0 — arrumar a casa e trocar a base (0.5.0, início)

1. Os itens baratos da revisão 03: X1 a X4 (o `transform` endurecido, os `mktemp`,
   o `git add` do Zed, o `gdb`), Q1 a Q13, H1.
2. **S2**: as quatro estáticas do motor (`spanned_end`, `pending_cap`,
   `seed_node_count`, `seed_count`) passam para `KAst` ou `Emit`. Um motor sem
   estado de arquivo é o que se porta, e o que se usa como biblioteca.
3. **Q9 e M3**: `-Wshadow -Wmissing-prototypes` no build, e o `stop_gen.c` dividido
   (o parser de `--instance` fora da escrita), porque 721 linhas misturadas são um
   péssimo primeiro módulo de `tool/`.
4. **A base real sob o `cgen` em C.** Hoje o `cgen` compila contra a base do
   bootstrap (`tools/transform/base/`), gerada pelo `transform`, que é outro
   dialeto, sem `KEEL_CHECK`. A Fase 0 troca isso: `gen/` passa a vir de
   `base/keel`, compilada pelo estágio 0 (`cgen --instance` para `KLexeme`,
   `KAstNode`, `KSymbol` etc.), e o `cgen` em C passa a usar os acessores
   checados da base real. É "a base compilada em keel", o primeiro passo
   concreto, ainda sem tocar uma linha do motor, e a primeira pergunta ao
   estágio 0 sobre como ele se sai sozinho. Quando isso fecha, o `transform` pode
   sair (§7).

   O que medir aqui: a base real checa `ptr(b, i)` contra `len`, e o motor às vezes
   escreve por índice no espaço entre `len` e `cap`. Cada caso é achado e vira
   uma troca no motor (`push`) ou uma pergunta à spec.
5. **Linha de base de desempenho.** Mede-se o tempo de
   `test/cgen/gen_golden.sh` (mediana de 5 execuções) e o pico de arena na
   0.4.1, e grava-se em `test/cgen/perf-baseline.txt`, versionado. É a
   referência do alarme da §6.4.
6. **O tempo da suíte.** Hoje passa de 10 minutos entre compilar, executar e
   comparar com os `expected/`; o port vai pressionar isso mais. Entra aqui:
   paralelizar os casos do `golden/` (`xargs -P` ou equivalente) e, se
   compensar medir, um cache por hash de (entrada, binário do `cgen`) para não
   regenerar o que não mudou.
7. **Oráculo de `#line 0`.** Um `#line 0` já apareceu numa saída gerada durante
   o uso do `hull` (achado não localizado ainda); nenhuma saída do
   `golden/` deveria conter isso. Vira checagem barata do `golden/run.sh`.

### Fase 1 — o piloto e as folhas (0.5.0)

1. **O piloto: `diag` ou `names`** (50 e 139 linhas). O primeiro módulo porta
   para responder o que o resto vai repetir: a política de nomes (§9 **[D3]**), onde
   o `.k` mora, como o `Makefile` o compila, como o cabeçalho gerado entra nos `.c`
   que ainda são C, como o depurador acha a linha (o `#line` aponta para o `.k`).
2. `lexer/` (11 arquivos, 886 linhas) e `token_predicates*`.
3. `diag` completo (`diag_messages.def` continua sendo gerado do catálogo por
   `diag-sync.py` e `gen-diags.py`; é uma ilha de C, e fica).

Aqui o `cgen` publicado já traz módulos compilados por keel: é a **estreia**.

### Fase 2 — símbolos, AST, declarações (0.6.0)

`symtab`, `ast`, `names`, `instances`, e do parser as declarações
(`parser_decls`, `parser_declarator`, `parser_header`, `parser_scan`,
`parser_delimiters`, `parser_keel`). Esta é a hora de decidir **[D5]** o formato das
tabelas do AST: `KAstNode` tem 128 bytes por entrada e é lido por coluna na
maior parte do tempo, o que é a forma de um `extent`. Também é a hora do índice da
tabela de símbolos (hoje linear, parser-design §2.1), registrado no ROADMAP
§5.1: portar `symtab` sem trocá-lo seria desperdiçar a ocasião.

### Fase 3 — as ilhas (0.7.0)

`parser_islands*`: ≈5 500 linhas, a parte mais densa. Sozinha já é maior que o
lexer, os símbolos e as declarações juntos. Sai em módulos pequenos, um por
arquivo, e é onde `outcome`, `match` e `defer` mais pagam, porque o código atual
repete o mesmo roteiro de erro e retorno prematuro.

### Fase 4 — o emissor (0.8.0)

`emit/*`: 10 mil linhas, 33 arquivos. Ordem: o núcleo de texto (`emit_core`,
`lines`, `writer`, `mangle`, `decls`), depois as construções de menos acoplamento
(`array`, `rangelit`, `else`, `index`, `subscript`), por último as que mexem
umas nas outras (`defer*`, `foreach`, `match`, `parallel`, `uses`, `instance`).
O `golden/` é o oráculo aqui, no sentido mais literal: cada construção do
emissor tem casos escritos à mão.

### Fase 5 — `tool/`, o fecho e a aposentadoria do bootstrap (0.9.0)

`tool/` (CLI, arquivos, `cc`), o estágio 2, e a retirada do `transform` se ainda
estiver de pé. Congelamento: nenhuma funcionalidade nova, só correção, até a
1.0.0. A 0.9.0 é a última etapa de desenvolvimento do `cgen` em keel.

## 5. O método de cada módulo

1. **Oráculo antes.** O módulo já tem teste em `test/cgen/unit/` ou é exercitado
   pela suíte e pelo `golden/`; se não tem, o teste vem antes do port, escrito à
   mão, nunca capturado da saída do módulo em C.
2. **Nível 1, transliteração.** O `.c` vira `.k`: cabeçalho `module`, `pub`/`priv`,
   `import`, e o corpo como está (C é legal em keel). Compila com o estágio 0,
   passa tudo, e é um commit. É barato, e já prova que o módulo atravessa o
   `cgen`.
3. **Nível 2, keel de verdade.** Em commits separados, cada um com o oráculo
   verde: `slice` e `buffer` no lugar de ponteiro e tamanho soltos, `outcome` no
   lugar de código de retorno, `defer` no lugar do `goto cleanup`, `match`,
   `foreach`, `extent` onde a forma é de colunas. Só entra o que deixa o código
   mais curto ou mais claro; a transliteração pode ficar como está se o ganho
   não aparece **[D4]**.
4. **O que o port tropeçar vira achado**, com repro mínimo, no fluxo de sempre.
5. **Portões** antes do commit de cada módulo: `test/run.sh unit cli parse gen`,
   o `golden/` inteiro, e o `make -C tools/cgen asan` ao fechar cada fase.

Quem faz: o Opus orquestra, lê, escreve os cartões e os oráculos e revisa; os
Haiku implementam cada cartão (um módulo, ou uma fatia dele) e só reportam depois
de passar a verificação. O `engine/emit` e o `parser_islands*` são integração
cirúrgica, e para esses vale escrever direto, sem subagente (é a regra da
memória do projeto sobre código de integração).

### Mudanças de build que o port pede

- O `Makefile` do `cgen` passa a gerar `.c`/`.h` de cada `.k` em um diretório
  próprio (`gen-k/`, ignorado pelo git), antes de compilar os objetos, na ordem
  de dependência dos módulos.
- `make boundary` (a fronteira do `engine/`) passa a ler também os `.k`: a
  regra "sem I/O, sem alocação" vale igual.
- Os testes unitários, hoje em C contra os `.c`, passam a ligar contra o gerado.
- `make asan` já aceita o `cgen` instrumentado; o gerado ganha as mesmas redzones.
- O mapa de símbolos para o `gdb` (`gdb/keel_gdb.py`) passa a ser usado de
  verdade, e o esqueleto dele, endurecido (X4).

## 6. Estágios e critério de aceite

- **Estágio 0:** o `cgen` da 0.4.1, em C, à mão.
- **Estágio 1:** o `cgen` em keel (parcial ou total, conforme a fase), compilado
  pelo estágio 0.
- **Estágio 2:** o estágio 1 compilando o `cgen` em keel de novo.

Para cada estágio, o aceite é o mesmo:

1. Compilando o `golden/`, **gera exatamente o `expected/` escrito à mão**, nos
   perfis c11 e c23, byte a byte.
2. **Passa a suíte do cgen inteira**, `unit cli lex parse diag gen golden docs`, e
   o alvo `asan`.
3. **O C do próprio `cgen` pode e deve diferir** entre os estágios; não é critério.
4. **Desempenho: medir e alarmar, não bloquear [D6].** Compara-se o tempo de
   `test/cgen/gen_golden.sh` (mediana de 5 execuções) e o pico de arena com a
   linha de base da Fase 0 (`test/cgen/perf-baseline.txt`), a cada fase. Um
   desvio de tempo acima de 1,5× dispara investigação, não trava o commit —
   keel não deveria piorar o desempenho (ao contrário, tende a favorecer
   vetorização), mas isso ainda não é medido o bastante para virar portão de
   aceite. A arena é determinística e não deveria mudar fora da D5; mudança
   nela entra sempre com justificativa registrada.

O estágio 2 existe para provar que o `cgen` em keel compila a si mesmo e que o
binário que sai continua passando nos dois oráculos. Se o estágio 2 falhar onde o
1 passa, o `cgen` tem um bug que o `golden/` ainda não cobre, e o bug entra no
`golden/` antes do conserto.

## 7. Bootstrap: de onde sai o estágio 0

Quem clona o repositório precisa de um `cgen` para compilar o `cgen`. **[D1,
decidido]** O estágio 0 é o binário da 0.4.1, com `coll` e `str` fechadas como
dependência em fonte (§2) — não `matrix` nem `tensor`, que o `cgen` não usa.
Duas fontes honestas para esse binário:

- **(a)** o binário da release anterior no `PATH`, ou apontado por
  `CGEN_STAGE0` — o caminho de quem desenvolve;
- **(b)** o C gerado do estágio 1, versionado no repositório e renovado a cada
  release (`bootstrap/`), de modo que `git clone && make` precise só de um
  compilador C — o que garante que o projeto sempre se constrói do zero.

As duas convivem: `bootstrap/` nasce já com o piloto da Fase 1 (não espera a
Fase 5) e cresce módulo a módulo. O hook de pre-push confere que `bootstrap/`
bate com o que o estágio 0 gera agora, para não ficar velho. Como verificação
extra (não critério de aceite, que continua sendo §6.1): o C do estágio 1 e o
do estágio 2, gerados do mesmo `.k`, devem sair byte a byte iguais — o `cgen`
é determinístico, e isso aponta um `bootstrap/` desatualizado cedo. O que o
`transform` faz hoje pelo `gen/` da base é o mesmo papel de (b), e o
`transform` sai quando a base real o substitui, na Fase 0, ou, se a Fase 0
mostrar que ele ainda é necessário, no fim da 5.

## 8. Versões

| Versão | Entrega |
| :-- | :-- |
| 0.4.1 | publicada; estágio 0 |
| **0.5.0** | **estreia do cgen em keel**: Fase 0 e a Fase 1 (piloto, lexer, diag). Há módulos compilados por keel no binário publicado |
| 0.6.0 | Fase 2: símbolos, AST, declarações |
| 0.7.0 | Fase 3: ilhas do parser |
| 0.8.0 | Fase 4: o emissor |
| **0.9.0** | Fase 5: `tool/`, estágio 2, congelamento |
| **1.0.0** | o lançamento: site no github.io, documentação inteira em inglês, o `cgen` todo em keel |

A 1.0.0 não é só o último commit do port: é o lançamento, com tudo o que isso
pede (site, documentação em inglês, a história de adoção incremental contada com o
`cgen` como exemplo). Esse trabalho tem plano próprio, que este documento não
cobre. **[D2, decidido]** O mapa acima é a proposta, com flexibilidade: as
versões intermediárias podem se mexer; o que não muda é que **cada uma sai com
o golden e a suíte verdes, e traz achados fechados**. Se uma fase se alongar,
sai uma versão intermediária de correção sem parar o port. Em particular, a
Fase 1 só abre com `coll` e `str` fechadas (§2); se a 0.5.0 chegar ao fim da
Fase 0 sem isso, ela sai só com a Fase 0 (casa arrumada, base real), e a
estreia (piloto, lexer, `diag`) passa para a 0.6.0, com o restante deslocado.

## 9. Decisões

Todas fechadas em 2026-11-26.

| # | Decisão | Fechada como |
| :-: | :-- | :-- |
| D1 | De onde sai o estágio 0 (§7) | as duas: (a) binário da 0.4.1 no `PATH`/`CGEN_STAGE0`, com `coll`+`str` fechadas em fonte; (b) o C do estágio 1 versionado em `bootstrap/`, nascendo já no piloto e renovado a cada módulo; conferido pelo pre-push |
| D2 | Mapa de versões da §8 | o da tabela, com flexibilidade; portão explícito: a Fase 1 só abre com `coll`+`str` fechadas, senão a 0.5.0 sai só com a Fase 0 e tudo desloca uma versão |
| D3 | Política de nomes | o módulo keel já dá o prefixo (`KAst`, `KSymbol` já existem); sem renomeação em massa das chamadas de C, só o nome correto de cada coisa; revisitar no piloto da Fase 1 se aparecer atrito |
| D4 | Nível 1 basta, ou todo módulo vai ao nível 2? | nível 2 só onde compensar; nível 1 (C legal em keel) fica onde não compensar — o que importa é que no fim tudo esteja em `.k`, não que todo módulo chegue ao nível 2 |
| D5 | O AST em `extent` (colunas), ou o `buffer` de structs de hoje | medir na Fase 2 e decidir depois; ligado à discussão à parte sobre `parallel` sobre `extent` — só vale a troca se medir ganho real de desempenho (hoje discutível) |
| D6 | O teto de desempenho dos estágios | sem teto de aceite — keel não deveria piorar desempenho, mas isso não é medido o bastante para travar o port nisso; mede-se contra a linha de base da Fase 0 e alarma-se (investiga, não bloqueia) a 1,5× em tempo; arena sem teto, mudança só com justificativa (§6.4) |
| D7 | Onde mora o `.k` do motor | ao lado do `.c`, aos poucos, durante toda a migração; o que muda é o C/H *gerado* (`gen-k/`), que sai do commit e entra no `Makefile` — não o `.k` fonte |

## 10. Riscos

- **O `cgen` em keel só funciona se o `cgen` em C funciona nos recursos que o
  próprio código dele usa.** Risco baixo: o `cgen` já está em uso real (o
  próprio `hull`, os casos do golden), então `match`, `defer` e o
  resto já são exercitados. Se ainda assim um bug do estágio 0 bloquear o
  port de um módulo, o remédio é o fluxo de achados: o bug entra no `golden/`,
  é consertado em C, e o estágio 0 passa a ser a release seguinte.
- **Texto e tabelas.** O motor trabalha com `keel_slice_char`, comparação de
  nomes, tabela de símbolos, ordenação de edições, e `printf` do `tool/`. A
  pré-condição da §2 é exatamente isto: `coll` precisa trazer `map` de
  `strview` e um comparador de ordenação, e `str` precisa trazer `strbuf`,
  `strview` e a comparação contra literal C sem `strlen` repetido. Falta
  disso faz o port voltar a ser C com extensão `.k`.
- **Tempo de compilação, e o tempo da suíte junto.** Cada `.k` passa pelo
  `cgen` antes do `cc`; o ciclo de edição do `cgen` fica mais lento. Mas o
  problema já existe hoje: a suíte inteira já passa de 10 minutos entre
  compilar, executar e comparar com os `expected/`, e o port vai pressionar
  isso mais. Medir no piloto e ajustar o `Makefile` (dependência por módulo,
  não por arquivo); a Fase 0 já entra com paralelização e cache dos casos do
  `golden/` (§4).
- **Um `#line 0` já apareceu numa saída gerada**, ao usar o `hull` (achado
  ainda não localizado com precisão). A Fase 0 ganha uma checagem barata no
  `golden/run.sh` contra isso (§4), para não deixar passar de novo sem ser
  notado.
- **Diagnósticos do depurador.** O `#line` aponta para o `.k`, ótimo, mas o
  `gdb` precisa do mapa; a Fase 1 mede se o fluxo de depuração fica pior ou melhor.
- **Fadiga de migração.** 22 mil linhas é muito. As fases são cortadas para que
  cada uma entregue um `cgen` publicável, e nenhuma depende da seguinte.

## 11. Fora do escopo

Mudança de linguagem, novo normativo, Windows, paralelizar o carregamento de
módulos (embora o S2 o torne possível), e a 1.0.0 em si (site, tradução).

## 12. Registro do port

Este é o projeto que prova a razão de existir da keel: migração para um
ambiente mais seguro, com mais produtividade na escrita do que C, num software
médio — não um exercício de brinquedo. Essa história é parte da entrega, não
um subproduto; é matéria-prima do relato de adoção da 1.0.0 (§8).

Cada fase fechada (§4) ganha uma entrada em `design/cgen-em-keel-logbook.md`,
com o mesmo modelo:

- **O que portou.** Módulos, de que nível (§5) para que nível.
- **Dificuldades.** O que o port tropeçou, com link para o achado
  (`achados/README.md`) quando virou um.
- **Ganhos e prejuízos.** Legibilidade, tamanho do `.k` contra o `.c` que saiu,
  o que `outcome`/`match`/`defer`/`foreach` substituíram e como ficou.
- **Métricas.** Linhas antes/depois, tempo de `gen_golden.sh` e pico de arena
  contra `test/cgen/perf-baseline.txt` (§6.4).
- **Lições.** O que valeria para quem for portar um projeto C médio para keel,
  fora do `cgen`.

O diário é o rascunho; o relato final da 1.0.0 (fora do escopo deste
documento, §11) o consolida.
