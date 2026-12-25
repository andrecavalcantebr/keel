<!--
   FILE: cgen-em-keel-logbook.md
   DESC: cgen em keel — diário de bordo (logbook)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# cgen em keel — diário de bordo (logbook)

Documento **não normativo**. Registra, fase por fase, como o `cgen` passa de C
para keel: o que foi portado, o que tropeçou, o que ganhou e o que vale para
quem for portar um projeto C médio. É o rascunho do relato de adoção da 1.0.0;
o plano está em [`cgen-em-keel.md`](cgen-em-keel.md) (§12 define este modelo).
Todo `vessel` tem um logbook: este é o do porte.

Regras do diário:

- Uma entrada por fase fechada, escrita **no dia em que a fase fecha**, não
  depois: o que se esquece primeiro é o atrito.
- O fato vem com o commit ou o achado que o prova. Opinião fica marcada como
  tal.
- Dificuldade que virou achado leva o link para `achados/`; dificuldade que
  era do porte (e não da keel) também entra, porque é o que o leitor vai
  encontrar.
- Números são medidos (`wc -l`, `test/cgen/perf-baseline.txt`), nunca estimados.

> © 2026 Faculdade de Engenharia Elétrica e de Computação, Universidade
> Federal do Amazonas (FEEC/UFAM). Licenciado sob
> [CC BY-SA 4.0](../LICENSE-DOCS.md) ([tradução](../LICENSE-DOCS.pt.md)).

---

## Caderno de atrito

Uma linha por tropeço, escrita **na hora** em que ele acontece; as entradas de
fase saem daqui. Formato: `data · módulo · o que tropeçou · destino` (achado
`E0n`, correção no porte, ou "fronteira da linguagem"). Se esta seção passar de
uns 80 itens, ela se muda para `cgen-em-keel-atrito.md` e o logbook passa a só
apontar para lá.

- 2026-12-10 · engine · S2: a revisão 03 listava 4 estáticas, o `grep` achou mais:
  `diag.c` (`muted`, `werror`), `parser_header.c` (`store`, `used`), `use_paths.c`
  (`static KModule self`), `parser_delimiters.c` (`open`, `groups`), os `static Surface`
  e o `static Ctx` de `parser_islands.c`. As 4 listadas saíram (para `Ctx.seed` e `Emit`);
  as outras ficam: são buffers de trabalho ou política global, sem efeito entre arquivos,
  mas impedem um motor reentrante. · *lição:* conte as estáticas com `grep`, não com a
  revisão; o inventário de quem escreveu o código sempre sai curto.
- 2026-12-10 · engine/emit · `k_em_note_cap` existia porque os analisadores de `defer` e
  `parallel` recebiam só `ast`, sem o `Emit`: um canal lateral global entre dois pontos do
  mesmo arquivo. Resolvido passando o `Emit` aos dois `k_em_handles_*`. · *lição:* estado
  global quase sempre é parâmetro que faltou numa assinatura, e o porte o torna visível,
  porque em keel o `Emit *e` tem de ser escrito.
- 2026-12-10 · tool, lexer · Q9: ligar `-Wshadow -Wmissing-prototypes` deu 45 avisos, 38
  deles protótipos. Causa única: cada `.c` repetia à mão o `extern` da função de outro `.c`
  (`k_lexer_peek_at` em 8 arquivos, 12 `cgen_*` em `main.c`), em vez de incluir o cabeçalho.
  A assinatura podia divergir sem o compilador notar. Ao incluir o cabeçalho certo apareceu
  de graça o Q5 (`enum TKPpKind` definido duas vezes). · *lição:* em C, `-Wmissing-prototypes`
  é o primeiro filtro de um porte: o que ele acusa é exatamente a fronteira de módulo que o
  `.k` vai exigir declarada (`pub`). Dois testes unitários compilam um `.c` sozinho, sem `-I`;
  por isso `match_option.c` e `roots.c` ganharam um `args.h` sem dependências: o desenho que
  o porte pede (módulo pequeno, sem tirar o mundo junto) já era o que o teste cobrava.
- 2026-12-10 · tool · M3: `cgen_stop_after_instance` tinha 240 linhas e fazia duas coisas, ler
  o texto do `--instance` (módulos, família de verbos, função sobre protocolo) e emitir. A
  leitura virou `instance_use.c` (151 linhas), que não escreve nada e devolve uma estrutura;
  `stop_gen.c` caiu de 759 para 622. O erro antes destruía o `loader` em cada `return`;
  agora quem chama destrói uma vez (`defer` no `.k`). · *lição:* o porte para `outcome` e
  `defer` rende onde há `cleanup` espalhado; extrair a função antes mostra onde ele está.
- 2026-12-10 · tool · revisão 03, Q1/Q3/Q6/Q7/Q10/Q11 (cada um com teste escrito antes e visto
  falhar): `--instance` grande demais saía com rc 2 e nenhuma linha (agora nomeia
  `CGEN_USE_CAP`); arquivo ilegível dava duas linhas, a segunda com nome vazio e `1:1`
  inventado (agora uma, rc 2); `#line` não escapava `\` do caminho; a fonte é checada antes
  da base; um `.keel.<pid>.tmp` de um crash anterior travava a escrita (agora só um arquivo
  regular do mesmo dono é removido; symlink continua recusado). Três lições para o porte:
  (1) dois testes antigos (`base_dir.sh`) codificavam uma ordem que era acidente, não
  decisão: usavam `hello.k` inexistente só para exercitar a base; ao inverter a ordem foi
  preciso dar-lhes uma fonte real. Um oráculo que depende de um efeito colateral quebra no
  porte. (2) **Q7 não se reproduz**: o limite de escrita dos imports (1024) dispara antes, a
  1023, então a lista de fontes do depfile nunca é cortada. O conserto ficou como defesa, e o
  teste guarda o que é observável. Não corrigir o que não se consegue ver falhar é uma
  disciplina que vale o custo de ter um teste que não passa de vermelho a verde.
  (3) o Q1 audita 43 `return 2`: só 1 era realmente mudo (`--instance`); os outros vêm depois
  de uma mensagem ou de um erro de alocação que já imprime. Contar linhas de `return` mede
  o código, não o defeito.
- 2026-12-10 · docs e scripts · X2 (três scripts com nome previsível em `/tmp`), X3
  (`install-zed.sh` agora adiciona só o que copiou), X4 (`keel_gdb.py` pula linha malformada),
  Q2 (o `-f` dizia "ignoring timestamps"; a spec §4.1 diz que ele escreve mesmo idêntico: o
  texto de ajuda era o errado, e `closure_mtime` fica porque é a reserva da regra de
  *staleness* da §5), Q4, Q8, Q12 e H1 (`__pycache__` no `.gitignore`).
- 2026-12-10 · suíte · item 6 da Fase 0: o tempo da suíte vinha dos testes `unit` e `cli`,
  que recompilam o `cgen` com sanitizadores e são independentes entre si. Passaram a rodar
  `TEST_JOBS` de cada vez (padrão: nproc), com a saída na mesma ordem
  (`test/cgen/run_one.sh`). `test/cgen/run.sh` inteiro: de mais de 10 min (a suíte toda,
  com o golden) para 2 min 21 s (sem o golden, que leva 36 s). Sem cache por hash: não foi
  preciso. · *lição:* medir antes de otimizar: o golden, que parecia o lento, é o mais
  rápido; e a paralelização só foi segura porque cada teste já usava `mktemp`, ou seja,
  a disciplina de isolamento já estava paga. Para o porte, isso importa: cada módulo
  portado vai pedir uma rodada da suíte.
- 2026-12-10 · emit · achado A (instância sobre `typedef struct` do próprio módulo): o
  hand-written expected do golden 101 errou numa linha (omiti o `#include "stock.type.h"`
  do `.h` da instância; o backend §4.3.2 regra 3 manda incluir o `.type.h` de todo tipo por
  valor nas assinaturas) e o gerador estava certo: **a divergência entre o esperado e a
  saída nem sempre é bug do gerador**, e foi a spec, não o `cgen`, que decidiu. Também
  acusou um vício: `k_em_supported_declaration` é compartilhada com instâncias, então o nó
  `instance` foi tratado no laço do módulo e não na função comum, para não mudar o que
  uma instância aceita. · *lição:* num porte, o oráculo escrito antes continua sendo
  falível; a spec é a instância de recurso, e vale anotar qual regra decidiu.
- 2026-12-10 · engine/emit · **achado B (fechado: `unknown-argument-type`)**, saído da sondagem do item 4: o motor
  guarda seus oito tipos de elemento (`KLexeme`, `KAstNode`, ...) em cabeçalhos C
  (`engine/storage_types.h`), e em keel o `buffer.buffer KAstNode` só forma instância se o
  tipo for conhecido do keel. Um tipo de `import_c` não é: não forma instância e sai
  `keel_buffer KAstNode *b` com a chamada passada verbatim, sem diagnóstico (registro em
  `achados/README.md`). O André decidiu em 2026-12-10: keel não lê o que vem de `import_c`/`extern_c`,
  então usar um símbolo C onde keel precisa conhecer o tipo é erro, com diagnóstico próprio
  (spec §4.2); o resto do mar de C continua passando. **Consequência para o porte:** esses oito tipos têm de virar
  `typedef struct` em keel antes de o primeiro contêiner deles ser instanciado; é o
  caminho natural do nível 1 (C legal em keel), mas muda a ordem do plano: o primeiro
  módulo a portar não é `diag` nem o léxico, são os tipos de armazenamento. · *lição:*
  uma dependência de dados (quem define o tipo) manda mais na ordem do porte que a
  hierarquia de módulos do plano.

---

## Modelo de entrada

```
### Fase N — título (versão, data de fechamento)

- **O que portou.** Módulos; nível do plano §5 (1 transliteração, 2 keel de verdade).
- **Dificuldades.** O que tropeçou; link para o achado quando virou um.
- **Ganhos e prejuízos.** Legibilidade; linhas do .k contra o .c; o que
  outcome/match/defer/foreach substituíram e como ficou.
- **Métricas.** Linhas antes/depois; gen_golden.sh e pico de arena contra
  test/cgen/perf-baseline.txt.
- **Lições.** O que vale fora do cgen.
```

## Antes do porte (2026-11 a 2026-12)

Antes de portar uma linha, o projeto já ensinou coisas que valem para qualquer
migração C → keel. Ficam aqui porque são parte da história, e porque foram
aprendidas **usando** a linguagem em código de verdade, não testando-a.

- **Bibliotecas reais antes do projeto real.** A `keel_libs` (hoje `hull`:
  `coll`, `str`, `matrix`, `tensor`) foi escrita para depurar a linguagem. Os
  achados que ela produziu (typedef de outro módulo na instância, `walk` sobre
  typedef, `dim` em instância, procedência de empréstimos) eram invisíveis ao
  `golden/`, que é escrito por quem conhece a linguagem. *Lição:* antes de
  migrar o programa, migre uma biblioteca que ele usaria; os defeitos de
  fronteira aparecem lá, mais baratos.
- **O porte começa pela varredura do gerador, não pelo porte.** O ROADMAP §5
  decidiu (2026-11-27) reduzir os caminhos paralelos do gerador antes de
  portá-lo, para não levar duplicação para keel. *Lição:* arrumar em C o que é
  confuso antes de traduzir; keel não conserta estrutura ruim.
- **Oráculo escrito à mão, independente da ferramenta.** O `golden/` não é
  capturado do `cgen`; o aceite de cada estágio é gerar o `expected/` byte a
  byte. *Lição:* um porte sem oráculo externo ao código portado só mede se o
  porte concorda consigo mesmo.

## Fase 0 — arrumar a casa (0.6.0, 2026-12-10; item 4 em 2026-12-25)

A Fase 0 do plano (§4) estava com tudo por fazer em 2026-11-27 (a 0.5.0 foi para a
estabilidade dos achados da `hull` e saiu sem ela). Fechou-se em 2026-12-10, na branch
`0.6.0`, **menos o item 4 (a base real no lugar do `transform`)**, que se mostrou um
problema de projeto, não de execução.

- **O que portou.** Nada ainda: é a fase de arrumação em C. Feitos: item 1 (revisão 03:
  X2, X3, X4, H1, Q1–Q8, Q10–Q12; X1 e Q13 são do `transform`, que sai com o item 4), item 2
  (S2), item 3 (Q9 e M3), item 5 (linha de base), item 6 (tempo da suíte), item 7 (`#line 0`).
- **Dificuldades.** (a) A revisão 03 contava 4 estáticas, o `grep` achou 15 variáveis de arquivo (S2 trata as 4;
  o resto está no caderno acima). (b) O Q9 acusou 38 protótipos duplicados à mão, e ao
  corrigi-los apareceu o Q5 de graça. (c) Dois testes antigos codificavam um acidente (Q10).
  (d) O Q7 não se reproduz (o limite de escrita dispara antes). (e) **Item 4, a base real:**
  a sondagem abaixo.
- **Ganhos e prejuízos.** `stop_gen.c` 759 → 622 linhas (+ `instance_use.c`, 151);
  `-Wshadow -Wmissing-prototypes` ligados nos três perfis, **zero** avisos; `Emit` e `Ctx`
  não dependem mais de estado de arquivo nas 4 estáticas do S2; a suíte do `cgen` (sem o
  golden) de mais de 10 min para 2 min 21 s, com o golden 36 s. Prejuízo: `Ctx` cresceu
  ~190 KB (a tabela de seeds agora mora nele; ele já tinha 260 KB e é local de pilha).
- **Métricas.** Linha de base em `test/cgen/perf-baseline.txt` (commit `v0.5.0-38`,
  Ryzen 7 5825U): `gen_golden` 21,4 s, só o `cgen` 16,6 s, pico de arena **3 272 014** bytes
  numa invocação, **299 731 396** somados em todas as invocações do `gen_golden`. Suíte do `cgen` 2 min 21 s.
- **Lições.** Ver o caderno: contar com `grep` e não com a revisão; `-Wmissing-prototypes`
  é o primeiro filtro do porte; um oráculo que depende de efeito colateral quebra; medir
  antes de otimizar; um teste que não consegue ficar vermelho (Q7) mostra que o defeito
  não existe, e isso também é achado.

### Item 4 — a base real sob o `cgen`: o que a sondagem mostrou

O plano (§4, item 4) supunha `cgen --instance` para `KLexeme`, `KAstNode`, `KSymbol` etc.
Foi testado com o `cgen` da `ef23a34c` (o estágio 0 de hoje):

1. **A API é a mesma.** Os nomes que o motor usa (`keel_buffer_T_ptr` em 308 pontos,
   `keel_slice_char` em 862, `from`, `push`, `at`, `keel_arena_*`) existem iguais na
   base real. A base real acrescenta `keel_arena_generation` e faz `ptr` checar contra
   `len` (era o que se queria medir).
2. **`--instance` não aceita tipo C do motor:** `--instance "keel.buffer.buffer KLexeme"`
   → `invalid-instance`; `instance buffer.buffer CLex;` (typedef vindo de `import_c`) →
   `instance-not-modifier`. É a fronteira da spec (`known-type`), não bug.
3. **A instância nasce por uso, não por declaração, para tipo C:** `pub int f(buffer.buffer
   CLex *b)` compila e gera os cabeçalhos; `instance buffer.buffer CLex;` não. Um módulo
   `cgen_storage.k` que *use* cada contêiner é a via provável.
4. **Achado A (fechado em 2026-12-10, golden 101):**
   ```
   module m;
   import keel.buffer as buffer;
   typedef struct { int a; } KLex;
   instance buffer.buffer KLex;      // implementation-limit, sem posição
   ```
   a mesma `KLex` usada numa assinatura compila. Causa: `k_em_supported_placement` só
   aceitava módulo com `module`/`import`/`instance` e nada mais, e a spec §4.9 não pede
   isso (o `instances.k` por projeto é idioma, não regra). Conserto: o módulo misto segue
   o caminho comum, com os `.h` das instâncias colocadas no mesmo conjunto de includes e os
   corpos colocados depois do código próprio. Está no registro (`achados/README.md`).
5. **O bloqueio de fundo é de ordem:** `engine/lexer/lexer.h` inclui
   `keel/keel_slice_char.type.h`, ou seja, o motor em C depende da base *gerada* já para
   declarar `KToken`, e `KToken` é o elemento de `KLexeme`. Gerar a base real exige duas
   etapas (primeiro a família de `char`, que `--instance` faz; depois os oito tipos do
   motor, com os cabeçalhos da primeira no caminho), e o `Makefile` do `cgen` hoje as faz
   numa só passada pelo `transform`.
6. **Não se testou** a troca nas 308 chamadas de `ptr` com a checagem ligada (a medida
   que o plano pede): fica para quando o passo 5 existir.

**Próximo passo exato do item 4:** (i) ~~conferir o achado A~~ feito, era bug do emissor; (ii)
os oito tipos de armazenamento declarados em keel (achado B) e a ordem em duas etapas no
`Makefile`;
(iii) com isso gerando `gen/`, rodar a suíte inteira contra a base real e tratar cada
escrita entre `len` e `cap` como achado; (iv) só então aposentar `tools/transform`.
Como o achado A era bug e não fronteira, `instance` sobre um tipo declarado no próprio
módulo já funciona; para os tipos C do motor (`import_c`) continua valendo a instância por
uso, numa função-âncora.

### Item 4 — fechado (2026-12-25)

- **O que portou.** Os oito tipos de armazenamento viraram keel (`engine/storage.k`), e `KAst` e
  `KSymbolTable`, que os contêm, também (`engine/tree.k`). O motor é compilado contra
  `base/keel`, e `tools/transform` saiu do repositório. Dos cabeçalhos ficam os enums e os limites
  (`storage_kinds.h`) e uma ponte (`storage_types.h`) que mantém os nomes curtos nos ~310 pontos
  de uso; ela sai no nível 2.
- **O passo 5 da sondagem estava errado.** Não há duas etapas: o `cgen` não lê o que vem de
  `import_c`, então a ordem só importa para o `cc`, que roda depois de tudo gerado. Uma passada
  gera a base e o motor juntos.
- **A medida que o plano pedia.** Nenhum acesso do motor caía entre `len` e `cap`: com `ptr`
  checado, a suíte e o `asan` passaram sem um aborto (com controle negativo, para saber que a
  checagem dispara). Cinco pontos escreviam `ptr(&b, b.len++)`, forma que a checagem não vê, porque
  o `len` já subiu; viraram `push`. O começo de um texto no fundo de uma tabela pode ser igual a
  `len` quando o texto é vazio, e por isso não é `ptr`: é `k_text_at`.
- **Dificuldades.** `alloc` da base aborta em `alloc-overflow`, e o cgen quer `NULL` e o seu
  diagnóstico: a guarda ficou em `tool/memory.h`. `from_memory` lê `generation` antes de zerar, e
  exige a variável inicializada. Os achados H e I (`achados/README.md`) saíram daqui.
- **Métricas.** Release, mediana de 7, mesma máquina: `parser/islands.k` 2,54 s → 2,78 s (+9,5%; +3,9%
  com `KEEL_CHECKS=0`), `emit/traversals.k` 378 ms → 386 ms (+2,3%). Arena idêntica, byte a byte
  (25 083 683 em `islands.k`). As checagens ficam ligadas no release: num compilador, parar é
  melhor que ler lixo.
- **Lições.** Uma sondagem que não testa a hipótese ("exige duas etapas") vira bloqueio de projeto;
  um protótipo de vinte linhas a derrubou. E uma checagem só prova algo depois de vista falhando.
- **Para o André.** O `cgen-tool-spec.md` §8 diz que `lib/src` traz "o C da sua base de apoio já
  gerado, porque o cgen ainda não compila a si mesmo"; já não descreve o que há (normativo, não
  editado).

## Fase 1 — o piloto: `diag` (0.6.0, 2026-12-11)

O primeiro módulo do motor em keel, para responder ao que o resto vai repetir (plano §4,
Fase 1, item 1). `diag` (63 linhas de C, uma tabela por X-macro e sete funções) por ser a
folha mais baixa: quase todo o resto do `cgen` o inclui, e ele quase nada inclui. Saiu em
2026-12-11, sozinho, antes de qualquer cartão para os Haiku: o piloto é integração
(Makefile, testes, nomes), e a regra do projeto é escrever integração direto.

- **O que portou.** `src/engine/diag.c` → `src/engine/diag.k` (nível 1: o C continua o
  mesmo, as funções ganham `pub` e o nome sem prefixo; `static` e as tabelas de X-macro
  ficam como estão). O cabeçalho à mão `diag.h` virou `diag_types.h` (só tipos e tabelas
  X-macro); o `diag.h` que os `.c` incluem agora é o gerado, com as assinaturas.
- **Como o C gerado entra no build** (D7). `make -C tools/cgen` passa por um alvo `kgen`
  antes dos objetos: cada `src/**/*.k` é gerado em `gen-k/` (ignorado pelo git) pelo estágio
  0 (`STAGE0`, padrão `cgen` no `PATH`). Sem estágio 0, o `Makefile` copia o mesmo C de
  `bootstrap/`, versionado (D1 b), de modo que `git clone && make` só pede um compilador C.
  `make -C tools/cgen bootstrap` renova a cópia, e `test/cgen/bootstrap.sh` (na suíte)
  falha se ela ficar velha. Os alvos `release` e `asan` e o `make dist` (`tools/dist/build.sh`)
  passam por `gen-k/` também.
- **Dificuldades (cada uma vira lição abaixo).**
  1. O nome C de uma função `pub` é *módulo + nome*: `k_diag_emit` em `module diag` sairia
     `diag_k_diag_emit`. Em keel o nome certo é `emit`, e o C é `diag_emit`; as 135 chamadas
     de fora mudaram de nome por `sed` (aviso do compilador não apanha chamada esquecida em
     C, o ligador sim). O plano D3 dizia "sem renomeação em massa"; para um módulo que sai
     de C, a renomeação é o preço, e é mecânica.
  2. A raiz do módulo é a pasta do arquivo (`-I src/engine`): `src/engine/diag.k` é o módulo
     `diag`, e não `engine.diag` (este geraria `engine_diag_emit`). `--dest-dir
     gen-k/engine` mantém o `#include "engine/diag.h"` de quem já inclui.
  3. Uma variável de arquivo com tipo C (`const KDiagEntry k_diags[...]`) é lida como
     variável keel e ganha o prefixo (`diag_k_diags`) e `extern` no `.h`: virou `pub const
     KDiagEntry table[...]`, usada como `diag_table`. Uma variável `static` com o mesmo
     nome de uma função `pub` (`werror`) colide, pois as duas viram `diag_werror`.
  4. O estágio 0 escreve um prelúdio `keel.type.h` ao lado do módulo; ele esconde o da base
     do bootstrap em `gen/` (o mesmo nome, outro conteúdo) e o `outcome` do motor não
     compila. O `Makefile` apaga o prelúdio gerado. Some quando a base real entrar (item 4).
  5. 32 scripts de teste compilavam `find tools/cgen/src -name '*.c'`: passaram a incluir
     `gen-k`. Um teste amarrado ao desenho de pastas quebra quando o desenho muda.
- **O que funcionou sem surpresa.** X-macros, `#define`/`#undef` e inicializadores com
  índice designado atravessam o `.k` como C. `import_c "engine/diag_types.h"` põe os tipos no
  `.type.h`. O `#line` aponta para `diag.k`, como se queria.
- **Métricas.** 63 → 74 linhas (os comentários dos protótipos, que moravam no `.h`, vieram
  para junto de cada função). Suíte (unit cli lex parse gen diag golden docs) verde; `asan` e
  `release` constroem.
- **Lições.** (a) O primeiro módulo custa a infraestrutura, não o código: 20 minutos no
  `diag.k`, o resto no `Makefile`, nos testes e na distribuição. (b) Em keel o prefixo do
  módulo é do compilador: portar `k_x_y` é renomeá-lo `y` no módulo `x` e consertar as
  chamadas, e quem fizer isso à mão num projeto grande perde uma tarde. Um projeto C que
  já tem prefixo por módulo (como este) migra quase sem pensar; um que não tem, ganha o
  prefixo de graça. (c) Variável de arquivo tem o mesmo prefixo que função.

## Fase 1 — o lexer (0.6.0, 2026-12-11)

Primeiro cartão para um Haiku (`tools/agents/tasks/L1-lexer-em-keel.md`, relatório em
`tools/agents/reports/L1-lexer-em-keel.md`): os 11 `.c` de `engine/lexer/` viraram cinco módulos
keel. Eu fiz antes a parte de integração (Makefile, raiz única, tabela de nomes); o Haiku fez a
conversão dos corpos e a renomeação das 280 chamadas, em 8 minutos, 51 chamadas de ferramenta.

- **O que portou.** `lexer.peek` (peek_at, splice_width), `lexer.scan` (os seis reconhecedores
  fundidos em um módulo), `token` (os predicados fundidos, mais `is_plain_else` e `is_keel_word`),
  `group_depth`, `lexer` (init, next). Nível 1. `lexer/lexer.h` virou fachada dos cabeçalhos
  gerados, e os tipos foram para `lexer_types.h`; quem inclui `engine/lexer/lexer.h` não mudou.
- **Dificuldades.**
  1. **Eu errei o `Makefile`** (uma linha velha sobrou depois de uma troca por script e ficou
     sobrescrevendo o nome do `.c` gerado). Passou despercebida porque o piloto, com um módulo só
     e sem subpasta, dava o mesmo nome nas duas definições. O Haiku parou, mostrou a linha e a
     correção, e não mexeu em arquivo fora do escopo, que é o comportamento certo. Lição de
     orquestração: um piloto com um caso só não exercita a infraestrutura; o primeiro cartão
     de verdade é o teste dela.
  2. **Achado C** (`achados/README.md`): `static const struct { ... } tabela[]`, válido em C, é
     recusado com `implementation-limit` sem posição. Achado por bisseção; contorno: `typedef`.
  3. `static` em função de módulo pede `priv` ou `pub` (`static-without-visibility`); o corpo C
     continuou igual, o prefixo do módulo é que apareceu (`lexer_is_letter`, `static` no C gerado).
  4. Tirar o prefixo cria colisão que o C não pega: `size_t splice_width = splice_width(...)`
     (antes `k_lexer_splice_width`); o Haiku viu lendo, o `cgen` não diz nada.
  5. `keel-name-shadowed`: uma variável local `token` sombreava o módulo `token`.
- **O que funcionou sem surpresa.** Chamada entre módulos keel (`import lexer.peek;` e
  `lexer.peek.at(...)`) sai como `lexer_peek_at(...)` no C gerado, com dependência acíclica
  verificada pelo `cgen` (imports-cycle); módulo `lexer` e submódulo `lexer.peek` convivem.
- **Ganhos e prejuízos.** 880 linhas de C em 11 arquivos → 854 em 5 `.k`, mais 76 de cabeçalhos
  manuais. A fusão em módulos coesos (um `token`, um `lexer.scan`) deixa o nome de cada função
  igual ao antigo, sem o `k_`: o plano de nomes (D3) saiu melhor do que o previsto. Prejuízo:
  o `cgen` do estágio 0 compila cada `.k` numa invocação, e o `make` fica com o passo `kgen`.
- **Métricas.** Comportamento idêntico em 228 fontes (retrato de `--stop-after=parse` antes e
  depois), golden 202 ok, suíte do cgen verde, build sem aviso.
- **Lições.** (a) Fundir é natural: o corte em um arquivo por reconhecedor era do limite de
  tamanho de arquivo, não do desenho; módulo em keel carrega quanto couber numa ideia.
  (b) Um cartão com tabela de renomeação, lista de arquivos e retrato de comportamento antes
  deu ao Haiku o que ele precisava para terminar sozinho, e as dúvidas dele vieram como
  perguntas, não como chutes. (c) O melhor retorno do Haiku aqui foi o relatório de
  dificuldades, que é o material deste diário.

## Fase 1 — `names`, `instances`, `ast` (0.6.0, 2026-12-11)

Segundo cartão (`L2-names-instances-ast.md`, relatório ao lado): as três folhas de dados do
motor. O Haiku levou 17 minutos e 51 chamadas; o retrato de 228 fontes confere e a suíte passa.

- **O que portou.** `names` (8 funções), `instances` (2), `ast` (6), nível 1. `ast.h` virou
  `ast_types.h` (a `struct KAst` e os protótipos do que continua em C); `names.h` e `instances.h`
  deixaram de existir, os cabeçalhos gerados os substituem sob o mesmo caminho.
- **Dificuldades.**
  1. **Erro do cartão (meu):** eu dei `k_lexemes` como função que "continua em C em outro
     arquivo", e ela é definida no próprio `ast.c`. O Haiku achou, e a solução dele foi um
     achado de método: `priv extern_c { ... }`. É a **válvula de escape para manter o nome C
     antigo**, sem o prefixo do módulo, de uma função que ainda não vale a pena renomear; o
     protótipo fica no cabeçalho de tipos à mão. Útil para todo o resto do porte.
  2. **Achado D** (`achados/README.md`): `role-missing` num wrapper `return lexer.next(lx, pp);`
     que só repassa o resultado; o Haiku resolveu com `child`/`parent` na assinatura.
  3. `keel-name-shadowed` no identificador `module` (nome de campo e local, três usos): `owner`.
  4. Funções internas com o nome de uma `pub` do mesmo módulo (`walk_qualifier`, `scan_file`).
- **Ganhos e prejuízos.** As chamadas ficam legíveis (`names.resolve(...)` em vez de
  `k_symbol_resolve(...)`), o nome C curto aparece de graça. Prejuízo pequeno: um módulo que
  precisa manter um nome C antigo tem de usar `extern_c`, e então deixa de ser keel.
- **Lições.** (a) O cartão tem erros, e o Haiku que os acha e os registra, em vez de inventar,
  vale mais que um que obedece. (b) `extern_c` é o instrumento de migração gradual do nome:
  uma função muda de dono sem mudar de nome até alguém escolher mudar.

## Fase 1 — as declarações do parser (0.6.0, 2026-12-11)

Terceiro cartão (`L3-parser-declaracoes.md`): sete arquivos de `engine/parser/` (`scan`,
`header`, `declarator`, `decls`, `delimiters`, `dump`, `keel`), 1 712 linhas de C, viraram
módulos keel `parser.*` (1 873 linhas de `.k`, com a documentação dos protótipos que vieram
do `parser.h`). O Haiku levou 15 minutos e 82 chamadas; retrato de 228 fontes igual, suíte verde.

- **O que portou.** Os módulos `parser.scan`, `parser.header`, `parser.declarator`,
  `parser.decls`, `parser.delimiters`, `parser.dump`, `parser.keel`. `parser.h` virou
  `parser_types.h` mais uma fachada, o mesmo desenho do lexer. Ficam em C: os cinco
  `parser_islands*.c` e o `parser_islands_internal.h`, a parte densa (≈5 500 linhas).
- **Dificuldades.**
  1. O cartão (meu) trazia a tabela de renomeação em nomes C, que servem para o C que sobra mas
     estão errados dentro de um `.k`, onde a chamada entre módulos é `parser.scan.opaque_until(...)`.
     O Haiku percebeu e usou a forma keel. **Lição para o próximo cartão**: duas colunas, "C que
     sobra" e "keel".
  2. Protótipos que moravam fora do `parser.h` (em `ast_types.h` e `lexer.h`) e eram de funções
     que viraram módulo: o Haiku os moveu para o cabeçalho gerado do módulo certo. A tabela
     não os listava; saberia se eu tivesse feito o `grep` dos protótipos além dos `.c`.
  3. `role-missing` de novo, em outro wrapper de `lexer.next` (`skip_suffix`): é o achado D, já
     com dois casos reais.
  4. `reserved-name`: `keel_name` (prefixo `keel_` é reservado para o C gerado). Renomeado
     `prelude_text`. É a primeira vez que o diagnóstico acha um nome do próprio `cgen`: o
     motor tinha uma variável que, em keel, seria recusada. Bom sinal da regra.
  5. `keel-name-shadowed` de novo em `module`.
- **O que ficou para depois.** Comentários de documentação de tipos em `parser_types.h`, ao lado
  de funções que saíram: o Haiku deixou como estavam, e a separação é trabalho de limpeza manual.
- **Ganhos e prejuízos.** Mais linhas (a documentação foi para junto de cada função), mas a
  superfície pública de cada módulo cabe no cabeçalho gerado (que só tem o que é `pub`). O
  `parser.h` de 609 linhas, onde tudo se misturava, deixa de existir.
- **Lições.** (a) O Haiku sustenta 80 chamadas e 7 arquivos num cartão bem dividido, e erra
  menos quando o cartão tem um oráculo de comportamento (o retrato) além da suíte.
  (b) Cada porte acha nomes reservados e sombreados no código antigo: o porte é também uma
  auditoria de nomes. (c) O trabalho que sobra para o orquestrador é de cabeçalho
  (quem inclui quem), e é onde o ciclo de `#include` aparece.

## Fase 1 — o núcleo de texto do emissor (0.6.0, 2026-12-11)

Quarto cartão (`L4-emissor-nucleo.md`): `writer`, `mangle`, `emit_core` (agora `emit.shared`), `lines`
e `decls`, 1 270 linhas de C, 72 funções públicas renomeadas pela regra `k_em_<x>` →
`emit_<módulo>_<x>`. O Haiku levou 23 minutos e 67 chamadas; retrato de 228 fontes igual.

- **O que portou.** Cinco módulos `emit.*`; `emit_internal.h` virou fachada sobre `emit_types.h` (os
  tipos `Emit`, `Edit` e as macros de capacidade) e os cinco cabeçalhos gerados. Pela primeira vez
  uma regra de nome por **padrão** no cartão em vez de tabela escrita à mão: o Haiku gerou a tabela
  com `grep` e a pôs no relatório antes de editar, como o cartão mandava.
- **Dificuldades.**
  1. **Ciclo de importação.** O cartão (meu) pôs `aggregate_declarators` e `put_aggregate_ref` em
     `emit.decls`, mas `lines` as chama e `decls` chama `lines`: o `cgen` recusa com
     `circular-import`. O Haiku as moveu para `emit.shared`. Em C o ciclo era invisível (dois `.c`
     que se chamam por um cabeçalho comum); em keel é erro, e obriga a pensar na direção das
     dependências. **É o primeiro ganho de projeto do porte**, e vai se repetir: o `foreach` e o
     `defer` do emissor vão pedir o mesmo.
  2. Uma função pública de `emit.shared` chama `k_em_traversal`, que mora em `foreach.c` (ainda C):
     a sonda de `loader_regressions.py`, que liga só um subconjunto do motor, precisou de
     `engine/emit/*.c`. Dependência de baixo para cima, que o porte do `foreach` vai resolver.
  3. Parâmetro com o nome de uma função `pub` do mesmo módulo: `cgen` não diagnostica e a chamada sai
     crua; o C recusa. Não é achado (em C seria o mesmo erro), mas é o mesmo tipo de colisão que as
     três portagens anteriores acharam à mão. Um diagnóstico `keel-name-shadowed` para função do
     próprio módulo ajudaria o porte; fica anotado, não pedido.
- **Lições.** (a) Regra de nome por padrão + tabela gerada pelo agente antes de editar é mais
  barata e menos sujeita a erro do que tabela minha. (b) Dependência cíclica de módulos é achado
  de projeto; vale tratar os `import` como um grafo desenhado antes de portar um grupo inteiro.

## Fase 1 — as construções simples do emissor (0.6.0, 2026-12-11)

Quinto cartão (`L5-emissor-construcoes.md`, que só aponta para o L4): `arrays`, `rangelit`, `elses`,
`indexing`, `subscript`, `core`, `generic`, `supported` (2 100 linhas de C, 25 funções públicas).
21 minutos e 64 chamadas do Haiku; retrato igual, suíte verde.

- **Dificuldades.**
  1. **Ciclo outra vez**: `emit.shared` chama `generic` (`put_mangled` → `generic_out`) e `generic`
     usava `tok` e `declared_at` de `shared`. O Haiku quebrou com uma cópia privada de `tok` em
     `generic.k` e movendo `uses_share` para `decls.k` (mover `put_mangled` cascatearia para
     `put_range`, 33 usos). Cópia privada é dívida: fica registrada para a limpeza do nível 2.
  2. **Achado E** (`achados/README.md`): `f(d->dim)` com `dim` campo-vetor sai `&d->dim`, bug
     real do `&` implícito, achado pelo porte (era invisível no C, onde o `&` é escrito à mão).
  3. Um `#define` num `.k` vai para o `.type.h` do módulo (como a spec diz da macro, §2, regra 16:
     sem namespace), e o facade o inclui em todo o motor: `ARROW redefined`. Renomeada
     `EMIT_ARROW`. Lição: macro de arquivo vira global na hora que o módulo vira keel.
  4. `keyword-shadowed` em `module` e `dim` (locais), `duplicate-verb-arity` entre uma `static` e
     uma `pub` do mesmo nome (o porte dá nomes iguais às duas em C, pelo prefixo).
- **Lições.** (a) O porte acha bugs do `cgen` onde o C faz à mão o que o `cgen` faria
  automaticamente (o `&`). (b) Tipos e macros locais de um módulo não têm onde morar além do `.k`;
  se vazam pelo facade, é sinal de que pertencem a `emit_types.h`.

## Fase 1 — rotinas, papéis e extents do emissor (0.6.0, 2026-12-11)

Sexto cartão (`L6-emissor-rotinas.md`): `roles`, `routine`, `defer_scope`, `constexpr_block`,
`use_paths`, `extents` (1 780 linhas). Foi o primeiro em que o Haiku **parou antes de editar**,
com o grafo de chamadas desenhado e três ciclos que o cartão (meu) não deixava resolver sem
copiar função: ele pediu a decisão em vez de copiar. Aprovei o plano dele por mensagem, e ele
terminou em 8 minutos (62 chamadas). Retrato igual, suíte verde.

- **Os ciclos e como se desfizeram.** (1) `generic.skip` chamava `roles` e `extents`, que importam
  `shared`, que importa `generic`: `skip` foi para `decls`. (2) `shared.put_mangled` chamava
  `is_extent`: `is_extent` e os auxiliares (≈80 linhas, mais os tipos `Extent`, `MAX_GROUPS`) foram
  para `shared`. (3) `shared.put_range` chamava a cadeia `cb_*` de `constexpr_block`, que chama
  `put_range` de volta: a cadeia (≈100 linhas) foi para `shared`. `shared` passou de 334 a 552
  linhas. É dívida registrada: `put_range` e `put_mangled` são de alto nível e moram num módulo de
  base; o nível 2 deve separá-los (um módulo `emit.put`, acima de `extents`, de `constexpr_block` e
  de `generic`).
- **Dificuldades.** `keel-name-shadowed` em `modifier` e `type` (locais); um `sed` que renomeou também
  a definição, resolvido; a primeira passada do `make` depois de mover funções entre módulos falhou
  no link com símbolo indefinido e a segunda funcionou (obj velho cujo `.c` gerado não mudou; fica
  como suspeita do `Makefile`, a investigar quando acontecer de novo).
- **Lições.** (a) Quando o cartão proíbe a saída fácil (copiar), o agente certo pede decisão; vale
  deixar a regra "pare e pergunte" explícita, e eu responder com a decisão e a consequência
  registrada. (b) Em C, `put_range` num módulo de base e `constexpr_block` acima dele eram dois `.c`
  que se chamavam sem custo; em keel o grafo de módulos é um desenho que o `cgen` fiscaliza, e o
  emissor tinha dois ciclos escondidos. O porte funciona como auditoria de arquitetura.

## Fase 1 — `defer`, `match` e `parallel` do emissor (0.6.0, 2026-12-11)

Sétimo cartão (`L7-emissor-defer-match-parallel.md`): `defers`, `matches`, `parallels` (2 060 linhas).
O cartão já trazia as regras aprendidas no L5/L6 (sem cópia privada, macros e tipos locais em
`emit_types.h`, e uma licença nova: criar `emit.common` se duas das três precisassem de algo em
comum). O Haiku levou 24 minutos e 64 chamadas e **não precisou da licença**.

- **Ciclo e solução.** `defer_scope` ↔ `match`: o único elo era `jump_target` chamando
  `match_break_owner`. Mover `match_break_owner` arrastaria 400 linhas da análise do `match`;
  o Haiku moveu `jump_target` para `matches` e `lowered_exit` para `defers`: nenhuma cópia, nenhuma
  API muda, e `defer_scope` deixa de importar `matches`. Melhor que a minha sugestão.
- **Mensagens de diagnóstico.** As mensagens de limite citavam `defer.c` e `parallel.c`; agora citam
  `defers.k` e `parallels.k`, e `limit_messages.sh` acompanha. (Texto de diagnóstico do cgen que
  nomeia arquivo de fonte do próprio cgen é acoplamento ruim; não é achado de spec.)
- **O `Makefile` tinha um bug de dependência**, visto pelo Haiku duas vezes (L6 e L7): depois de um
  `.k` mudar, o primeiro `make` ligava um objeto velho, e só o segundo consertava. Causa: a regra
  `$(kgen_c): $(GENKDIR)/.stamp` sem receita; o `make` não relê o mtime dos `.c` que o carimbo acabou
  de reescrever. Uma receita vazia (`;`) basta. Consertado e testado (um `.k` tocado reconstrói o
  objeto na primeira passada). **Lição:** o bug estava na infra que eu escrevi; os agentes o
  reportaram como "dúvida", e dúvida repetida de dois agentes é bug.
- Um `keel-name-shadowed` (`win`) e um `typedef` renomeado por precaução (`Plan` → `DeferPlan`).

## Fase 1 — `foreach` e `uses` do emissor (0.6.0, 2026-12-11)

Oitavo cartão (`L8-emissor-foreach-uses.md`): `traversals` (era `foreach.c`, 968 linhas) e `uses`
(946 linhas), os dois maiores arquivos que restavam. 22 minutos, 84 chamadas do Haiku.

- **O módulo `emit.common` nasceu** (a licença do L7, usada): seis funções que `uses`, `traversals` e
  mais três módulos já portados (`matches`, `parallels`, `use_paths`) precisavam (`type_symbol`,
  `own_declaration`, `detail_of`, `array_dim0`, `type_island_at`, `type_by_value`). Os três módulos
  anteriores ganharam um `import emit.common`: aprovei a decisão (a alternativa, chamar pelo nome C
  sem `import`, é a que `shared` usa para `uses` e `traversals`, e deixa dependência escondida).
  `shared` ainda chama por nome C duas funções de módulos acima dele
  (`emit_uses_range_use`, `emit_traversals_traversal`): é a dívida que o nível 2 resolve com o
  desenho `emit.put` já anotado.
- **Achado F** (`achados/README.md`): campo de `struct` chamado `array` → `implementation-limit`.
  O porte acha nomes de campo que a keel trata como palavra: `array`, `extent`, `module`.
- **Lições.** (a) `emit.common` saiu sem nenhum ciclo `circular-import` desta vez: o desenho em
  camadas (`writer` → `shared` → `lines`/`decls` → `common` → construções) já estava certo; a ordem
  em que os cartões foram escritos (de baixo para cima) valeu. (b) Os nomes de campo ou de local que
  colidem com as palavras do keel são o custo mais frequente do porte: `module` apareceu em quatro
  cartões. Um passo anterior ao porte do próximo projeto C: `grep -w` nas palavras do keel.

## Fase 1 — a entrada do emissor (0.6.0, 2026-12-11)

Nono cartão (`L9-emissor-entrada.md`): `nodes` (era `emit.c`), `files` e `instances`, a API que
`tool/` chama. 27 minutos e 99 chamadas do Haiku. **Com ele, `engine/emit/` não tem mais nenhum
`.c`: os 44 módulos do motor em keel, e `emit.h` virou fachada** (o mesmo desenho do lexer).

- **A API muda de nome.** `k_emit_file` → `emit_files_file`, `k_emit_instance_of` →
  `emit_instances_instance_of`; as chamadas em `tool/` acompanham. A alternativa (um módulo `emit`
  raiz com o nome curto `emit_file`) fica para o nível 2, quando a API for desenhada, e não herdada.
- **Duas decisões do Haiku que concordei.** (1) `instances` chama `instance_h`/`instance_c` de `files`
  pelo nome C porque importar daria ciclo (a alternativa, mover `emit_header`, é limpeza
  posterior). (2) A tabela de 16 analisadores de `nodes` virou uma função com `switch`: o `cgen`
  renomeia o `priv` dentro da tabela estática mas recusa `typedef` sob `priv extern_c`
  (`static-on-type`); um `switch` na mesma ordem faz o mesmo e é mais barato de ler.
- **O que parecia achado e não é.** O Haiku reportou (a) uma função `priv` chamada antes da definição
  que sai sem protótipo: em C também seria erro, o certo é o `draft` (protótipo) que a keel já
  tem (§4.1); (b) um `enum` de arquivo que usa o tamanho de uma tabela `priv` e vai para a camada
  de tipos, onde o nome `tab` já não existe com o prefixo: é a regra das camadas (backend §4.3.2),
  e a saída é calcular o tamanho de outra forma. Nenhum dos dois entra em `achados/`.
- **Lição.** O Haiku distinguiu bem, e relatou com repro, as duas coisas; mas só o orquestrador
  sabia ler o que era bug de spec e o que era expectativa de C. Triagem de achado é trabalho
  de quem conhece a spec, e eu a fiz verificando cada repro no `cgen` antes de aceitar.
- **O que falta no emissor.** Os comentários dos `.k` ainda citam `emit.c`, `files.c`, `instance.c` e
  outros (prosa, cerca de vinte `.k`).

## Fase 1 — as ilhas do parser (0.6.0, 2026-12-11)

Décimo cartão (`L10-ilhas-do-parser.md`): os seis `parser_islands*.c` (6 900 linhas, a parte
mais densa do motor) viraram **um** módulo, `parser.islands` (`islands.k`, 7 136 linhas). 14 minutos e
47 chamadas do Haiku, que escreveu dois scripts (colados no relatório) em vez de ler o arquivo.

- **Por que um módulo só.** Medi antes de escrever o cartão: o grafo de chamadas entre os seis
  arquivos tem ciclo em quase todos os pares (`parser_islands.c` é a base, chamada ~2 000 vezes
  pelos outros, e chama de volta `flow`, `types`, `closure` e `checks`). O `cgen` recusa `import`
  em ciclo, então dividir exigiria redesenho; fundir mantém o comportamento e deixa o desenho do
  motor como estava: a dívida está nomeada para o nível 2, com a medida do grafo.
- **Só duas funções saem do módulo** (`collect`, `collect_instance`); as outras 200 são `priv`, mais
  129 rascunhos (`priv T f(...);`) que fazem o papel dos protótipos de `parser_islands_internal.h`.
- **Dificuldades.** 26 `keel-name-shadowed` (locais `module`, `type`, `decl`...) e um `reserved-name`
  (`keel_decl`): resolvidos por renomeação local. O `make -j8` de um build limpo foi de 9,4 s a
  12,6 s (medida ruidosa; o tempo oficial é o do `gen_golden`).
- **Lições.** (a) Um módulo grande não é problema para o `cgen` (7 mil linhas passam sem
  `implementation-limit`). (b) 26 sombreamentos de nome em 7 mil linhas mostram o que o porte
  de qualquer base C vai achar: variáveis chamadas `module`, `type`, `decl`. São legais em C, e a
  keel pede outro nome. (c) O "nível 2" é, antes de tudo, desfazer ciclos: o próximo passo do
  projeto é a camada `emit.put`, a de baixo de `parser.islands`, o que `shared` deve parar de
  carregar; o grafo de módulos é o desenho que o motor nunca teve.

## Fase 1 — o `tool/` (0.6.0, 2026-12-11)

**O que foi portado.** Os 13 `.c` da ferramenta (`paths`, `output`, `report`, `read_source`, `roots`,
`base_resolve`, `match_option`, `run_cc`, `instance_use`, `stop_lex`, `stop_parse`, `stop_gen`, e
`tool.c` → `loading`) viraram `.k` sob a segunda raiz `src/tool`; `tool.h` virou `tool_types.h` mais
fachada. Só `main.c`, `build_info.c` e `memory.c` ficam em C. 1979 linhas de C → 1997 de `.k` (mais
`import`/`pub`/`priv`). Graça do grafo: sem ciclos, `loading` não importa nenhum `stop_*`.

**Dificuldades.**
- A primeira tentativa parou: `#define _POSIX_C_SOURCE` num `.k` sai depois do `<stdint.h>` do
  prelúdio (achado G). Decisão do André: `-D` nos CFLAGS. A segunda tentativa reaproveitou o WIP.
- `keel-name-shadowed`/`reserved-name` de novo (`module`, `output`, `keel_mod`); renomes locais.
- `long` é palavra do C: `match_option.named`. `report` colidia com `import report` em
  `loading`: `loading.diagnostics`.
- Os testes unitários que compilavam o `.c` direto passaram a compilar o `.c` gerado, o que exige
  `-I gen`/`gen-k` e `-D_POSIX_C_SOURCE`.

**Lições.** Nenhuma recusa do cgen nesta etapa: os achados dos portes anteriores (C–F) não
apareceram. Um agente interrompido deixa a árvore parcial; guardar o diff e voltar ao `HEAD`.
`.d` velhos exigem `make clean` ao remover `.c`.

## Fase 1 — fechamento: números (0.6.0, 2026-12-11)

Todo o `cgen` menos `main.c`, `build_info.c` e `memory.c` (2361 → 382 linhas de C na ferramenta e no
motor) está em `.k`: 58 módulos em `bootstrap/`, cerca de 23,4 mil linhas entre `.k` e cabeçalhos de
tipos. Suíte inteira e `make asan` verdes.

**Desempenho** (`test/cgen/perf.sh`, mesma máquina da linha de base de 2026-12-10, alarme em 1,5×):
`gen_golden` 21,07 s (linha de base 21,38 s, 0,99×); `cgen_only` 15,89 s (16,57 s, 0,96×). O porte
**não custou tempo**: o C gerado do `.k` é o mesmo C de antes, compilado pelo mesmo `cc`.

**Arena.** `arena_max` 3 272 014 → 3 272 014; `arena_total` 299 731 396 → 301 056 070 (+0,44%). A
mudança de antes do porte (commit `8b3f2069`, só o achado B e correções do cgen, sem nenhum `.k`)
já dava 301 046 542; o porte soma só 9 528 bytes (0,003%). O motivo é a coleta de ilhas do
`unknown-argument-type` e as correções do cgen desde o `v0.5.0-38`, não o porte. A linha de base
foi regravada neste commit.

**Dívida que fica** (nível 2): comentários que citam arquivos `.c` antigos foram trocados pelos
módulos novos, mas a prosa dos testes ainda cita `tool/*.c`; `src/engine/README.md` descreve a
árvore antiga em parte; o grafo cíclico de `parser.islands`; `emit.shared` como depósito.

## Para discutir com o André (reunido na madrugada de 2026-12-11)

Itens que a sessão sem supervisão não decidiu; nada aqui foi tratado como normativo.

1. **Macros de teste de recursos num `.k` (achado G).** `#define _POSIX_C_SOURCE` escrito num
   `.k` sai depois do `#include "keel.type.h"` (que inclui `<stdint.h>`), e a glibc já fixou as
   macros. Decisão tomada (o André aprovou a menor mudança): `-D_POSIX_C_SOURCE=200809L` nos
   CFLAGS do Makefile, dos testes e do `dist`. Em aberto: o cgen deveria emitir esse tipo de
   `#define` antes do prelúdio, ou a spec deveria dizer que ele não faz isso e que o usuário
   passa `-D` ao `cc`? Hoje a lição é: no `.k`, feature-test macro vai na linha de comando.
2. **Ciclos de importação.** O `circular-import` obrigou a mover funções de baixo nível para
   `emit.shared` (e criar `emit.common`), o que o deixou como "depósito". Dívida de nível 2:
   repensar as camadas do emissor e do `parser.islands` (grafo cíclico dentro de um módulo de
   7136 linhas).
3. **Cada `.k` repete `import_c` de um `*_types.h` à mão.** O padrão fachada (cabeçalho de tipos
   + fachada gerada) funcionou, mas só vale enquanto restar C; sair dele depende da base real
   (Fase 0, item 4: tipos de armazenamento do motor como `typedef struct` keel).
4. **Palavras reservadas em locais e campos** (`module`, `dim`, `type`, `decl`, `keel_*`) geram
   `keel-name-shadowed`/`reserved-name` em todos os portes; cada porte renomeia. Vale discutir se
   o diagnóstico deve valer para nomes de campos de `struct` C opacos.
5. **Achados C, D, E, F, G** em `achados/README.md` seguem abertos; B foi fechado (`unknown-argument-type`),
   com o limite conhecido de que a forma qualificada (`buffer.buffer CLex *b`) ainda não é coberta.
6. **Processo.** `verify.sh` roda `make clean`: só um agente por vez na árvore. O cartão deve dar
   a tabela de nomes em duas colunas (nome C e nome keel). Um agente interrompido deixa a árvore
   parcial: salvar o diff e voltar ao `HEAD` antes de relançar (L11: `/tmp/l11b/partial.patch`).
7. **L11 (`tool/`).** Concluída (commit `4e7b5889`); a primeira tentativa parou no item 1.
