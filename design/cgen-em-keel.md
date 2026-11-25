# cgen em keel — plano de desenvolvimento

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
  jeito de keel gera um C diferente do escrito à mão, e exigir o contrário seria
  exigir que o port imitasse o original. O oráculo é o que o `cgen` **produz**:
  compilando o `golden/`, cada estágio gera exatamente o `expected/` escrito à
  mão, nos dois perfis (§6).
- Reescrever por reescrever. O port de um módulo só vale se o módulo fica igual
  ou melhor de ler, de testar e de depurar; a regra de cada passo está na §5.

## 2. Pré-requisitos

1. **A `keel_libs` fechada** (coleções, `string`/`strview`, o que faltar para
   texto, tabelas e ordenação). O inventário do que o motor usa e como ficaria em
   keel está na §4; o André dispara o trabalho nas bibliotecas antes de começar a
   Fase 1.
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
4. **Desempenho:** o tempo de `test/cgen/gen_golden.sh` e o pico de arena não passam
   de um teto combinado **[D6]** (proposta: 1,5× o do estágio 0), medidos antes
   de cada fase.

O estágio 2 existe para provar que o `cgen` em keel compila a si mesmo e que o
binário que sai continua passando nos dois oráculos. Se o estágio 2 falhar onde o
1 passa, o `cgen` tem um bug que o `golden/` ainda não cobre, e o bug entra no
`golden/` antes do conserto.

## 7. Bootstrap: de onde sai o estágio 0

Quem clona o repositório precisa de um `cgen` para compilar o `cgen`. Há duas
fontes honestas **[D1]**:

- **(a)** o binário da release anterior (o estágio 0 é o `cgen` da 0.4.1 no
  `PATH`, ou apontado por `CGEN_STAGE0`);
- **(b)** o C gerado do estágio 1, versionado no repositório e renovado a cada
  release (`bootstrap/`), de modo que `git clone && make` precise só de um compilador C.

A proposta é fazer as duas: (b) é o que garante que o projeto sempre se constrói
do zero, e (a) é o caminho de quem desenvolve. O custo de (b) é o C gerado no
repositório e a disciplina de atualizá-lo; o ganho é nunca depender de um binário
que ninguém mais tem. O que o `transform` faz hoje pelo `gen/` da base é o mesmo
papel de (b), e o `transform` sai quando a base real o substitui, na Fase 0, ou, se
a Fase 0 mostrar que ele ainda é necessário, no fim da 5.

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
cobre. As versões intermediárias podem se mexer; o que não muda é que **cada uma
sai com o golden e a suíte verdes, e traz achados fechados**. Se uma fase se
alongar, sai uma versão intermediária de correção sem parar o port.

## 9. Decisões em aberto

| # | Decisão | Proposta | Quando |
| :-: | :-- | :-- | :-- |
| D1 | De onde sai o estágio 0 (§7) | as duas: binário da release anterior e o C do estágio 1 versionado | antes da Fase 1 |
| D2 | Mapa de versões da §8 | o da tabela | agora |
| D3 | Política de nomes: um módulo keel prefixa o símbolo com o nome do módulo; o motor usa `k_*`, e os `.c` que sobram em C chamam esses nomes | decidir com o piloto da Fase 1, com um caso real (`diag` ou `names`); o ponto é não renomear em massa as chamadas de C | Fase 1 |
| D4 | Nível 1 basta, ou todo módulo vai ao nível 2? | nível 2 só onde o ganho aparece; a transliteração pode ficar | por módulo |
| D5 | O AST em `extent` (colunas), ou o `buffer` de structs de hoje | decidir na Fase 2, medindo tempo e arena | Fase 2 |
| D6 | O teto de desempenho dos estágios | 1,5× em tempo, 1,0× no pico de arena do estágio 0 | antes da Fase 1 |
| D7 | Onde mora o `.k` do motor: `src/` ao lado do `.c`, ou árvore própria (`src-k/`) | ao lado, durante a migração; o `.c` e o `.k` do mesmo módulo nunca coexistem no mesmo commit | Fase 1 |

## 10. Riscos

- **O `cgen` em keel só funciona se o `cgen` em C funciona nos recursos que o
  próprio código dele usa.** Um bug do estágio 0 em, por exemplo, `match` ou
  `defer`, bloqueia o port daquele módulo. O remédio é o fluxo de achados:
  o bug entra no `golden/`, é consertado em C, e o estágio 0 passa a ser a
  release seguinte.
- **Texto e tabelas.** O motor trabalha com `keel_slice_char`, comparação de nomes,
  tabela de símbolos, ordenação de edições, e `printf` do `tool/`. Se a
  `keel_libs` não os traz do jeito certo na Fase 1, o port volta a ser C com
  extensão `.k`; a pré-condição da §2 existe para evitar isso.
- **Tempo de compilação.** Cada `.k` passa pelo `cgen` antes do `cc`; o ciclo de
  edição do `cgen` fica mais lento. Medir no piloto e ajustar o `Makefile`
  (dependência por módulo, não por arquivo).
- **Diagnósticos do depurador.** O `#line` aponta para o `.k`, ótimo, mas o
  `gdb` precisa do mapa; a Fase 1 mede se o fluxo de depuração fica pior ou melhor.
- **Fadiga de migração.** 22 mil linhas é muito. As fases são cortadas para que
  cada uma entregue um `cgen` publicável, e nenhuma depende da seguinte.

## 11. Fora do escopo

Mudança de linguagem, novo normativo, Windows, paralelizar o carregamento de
módulos (embora o S2 o torne possível), e a 1.0.0 em si (site, tradução).
