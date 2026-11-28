# keel — Roteiro

Documento **não normativo**. Diz em que ordem o trabalho vem e o que decide
cada passo. Não tem datas e não promete nada: o que vira contrato passa pela
discussão de sempre (proposta de texto, "sim", spec). As ideias em si, com o
argumento, moram em [`design/possibilidades.md`](design/possibilidades.md); aqui
só a sequência e os gatilhos.

## Onde estamos

A versão publicada é a 0.4.2 em `master` (2026-11-27): os achados da `keel_libs`
(A1 a A9, N1 e N2), com duas mudanças normativas novas (`modifier-argument-count`
e `typedef-aggregate-of-binder`, spec §4.3) e uma regra dita (§2.5). O `cgen` emite C11 e C23 para os 89 casos do `golden/`. Os
normativos são versionados e o `CHANGELOG.md` registra as mudanças. O que vem
depois está na §5: a `keel_libs` fechada e o `cgen` escrito em keel, com a
estreia na 0.5.0 e o lançamento na 1.0.0 (plano em `design/cgen-em-keel.md`).

## 1. Agora: documentação e bibliotecas

- **Manual (`keel-manual.md`).** Exemplos soltos 3.5, 3.8 e 3.9 e a
  reverificação dos exemplos *(verificado)* contra o cgen 0.2.0 (foram
  compilados com o 0.1.1).
- **Bibliotecas.** Atualizar `check_probes.py` e os resultados de `keel_maths`
  (dois probes de lacuna agora compilam) e rodar `make clean` ao trocar de
  compilador.

## 2. Em seguida: uso real alimenta o cgen

Os achados mais valiosos vieram de usar keel em bibliotecas de verdade
(`../keel_libs`: `coll`, `maths`), não de teste sintético. A regra é a mesma de
sempre: cada achado vira um caso no `golden/` (ou um teste em `test/cgen/`)
antes do conserto, e o que é fronteira da linguagem volta como prosa, sem
mudar o normativo às pressas.

- Coleções genéricas em `keel_libs/coll` como carga de prova.
- Matrizes e tensores em `keel_libs/maths`.
- Lacunas de cobertura dos diagnósticos e novas auditorias externas.

## 3. v1: casos que depuram a linguagem

A linguagem está fechada, salvo bug ou erro de spec; funcionalidade nova é
futuro (§4). A v1 **não** é uma biblioteca padrão canônica a construir. Com
protocolos e papéis conferidos em todos os módulos, qualquer biblioteca pode
ser "da stdlib", então o que se chamar de stdlib é só a escolha de um conjunto
de casos de uso que servem para depurar keel e o cgen.

As bibliotecas vivem em projetos independentes (`../keel_libs`, um repositório com `coll`,
`maths`). Os módulos de `base/` estão neste repositório porque as próprias
construções da keel dependem deles, e por nenhum outro motivo. O que as
bibliotecas acham volta para cá como relatório de bug (`achados/README.md`),
nunca como pedido de módulo novo.

Candidatos a caso de uso, em ordem de dependência. **Esta lista está
defasada** — escrita antes de as bibliotecas existirem — e muda conforme o
uso real mostra o que falta (o item 2 abaixo já caiu). Cada um só se torna caso
quando uma biblioteca real o pedir, e o que importa é o que ele revela na
linguagem:

1. `pair` — sem dependências; o primeiro exercício.
2. ~~`buffer(N)` / `slice(N)` e `slice.from`~~ — **não é preciso:** N colunas
   contíguas com o mesmo `len` e `cap` são exatamente um `extent` (spec §4.11), que a
   linguagem já tem. O que falta é a álgebra, que vem com o tensor
   (`keel_libs/maths`).
3. Coleções (`stack`, `queue`, `ring`) — já em `keel_libs/coll`.
4. `string` / `strview`.
5. `bitbuffer(W)` / `bitslice(W)`.
6. `grid` (`box(N)`, `index(N)`) — em parte em `keel_libs/maths`.
7. Cooperativo: `atomic`, `chan`, `barrier`.

## 4. v2+: extensões da linguagem

Cada uma tem seu gatilho de reabertura em `possibilidades.md`; nenhuma entra
sem caso real que o dispare.

`pub import` e `keel.pool` (índice geracional) entraram na 0.4.0.
O desenho anterior, com ponteiro e geração sobre arena, está arquivado em
`design/possibilidades.md`.

| Item | Gatilho |
| --- | --- |
| Protocolo nominal | verbo de protocolo sobre `T` no corpo de um genérico (hoje `T` é opaco); ainda por estudar a fundo |
| Moldes (`keel_code`) | engavetado; o caso real (conjunto ordenado) apontou antes para o comparador como eixo de instanciação |
| Comparador instanciado e inline (`instance ... by cmp`) — o único com impacto atual; v1+ ou v2+, a decidir | chave que `==`/`<` direto e a coluna-índice não cobrem (string, ordem do usuário); medido em 2026-11-15: 5× sobre o ponteiro guardado (`achados/`, B3/B6) |

Esta tabela está defasada e vai ser reestruturada: vários itens antigos já
foram descartados ou implementados. Até lá, só o que está acima é atual.

## 5. O cgen em keel: 0.5.0 a 1.0.0

O plano completo, com fases, método, estágios, bootstrap e decisões em aberto,
está em [`design/cgen-em-keel.md`](design/cgen-em-keel.md). Aqui, só o resumo.

- **Pré-requisito:** `coll` e `str` fechadas (`matrix`/`tensor` não entram; o
  `cgen` não os usa). De `str`: `strbuf`/`strview` com comparação contra
  literal C e `join_path`; de `coll`: `map` de hash com chave `strview` e
  ordenação por comparador. Não adianta iniciar o `cgen` em keel sem elas. A
  `keel_libs` mais a base compilada em keel já é, sozinha, um passo na direção
  de keel escrita em keel.
- **Antes do porte: a varredura crítica do gerador e da spec** (decidida em
  2026-11-27, depois de fechadas as pendências da Fase 0 e liberada a versão
  estável para a `keel_libs` e o `xprk`). O código de geração tem muitos `if`s e
  caminhos alternativos para coisas que são, na essência, a mesma: o que varia
  é a sintaxe com que a coisa é escrita, e não o que ela é (um `typedef`, uma
  variável de topo, um campo e um parâmetro carregam o mesmo símbolo, o mesmo
  tipo e os mesmos aliases; o qualificador próprio do módulo e o de um import
  são o mesmo qualificador). A varredura lê o gerador de ponta a ponta, mede o
  que de fato se emite para cada forma e reduz os caminhos paralelos a um: um
  nome keel é um nome keel, e só muda como ele entra na tabela de símbolos. A
  spec precisa do mesmo olhar: há regras que repetem, para um caso particular,
  o que o caso geral já define (alias, qualificador, resolução de protocolo).
  Entra em `design/` como relatório, com o que consolidar e o que cortar do
  normativo, e só então o porte começa; portar o gerador com os caminhos
  paralelos de hoje levaria a duplicação para keel.
- **0.5.0, a estreia.** Arruma a casa (os achados baratos da revisão 03: X1 a X4,
  Q1 a Q13, S2, Q9, a divisão do `stop_gen.c`), troca a base do bootstrap pela
  base real compilada pelo `cgen`, e porta o primeiro módulo e as folhas (léxico,
  `diag`). A partir daqui o binário publicado traz módulos compilados por keel.
- **0.6.0 a 0.8.0:** símbolos, AST e declarações; as ilhas do parser; o emissor.
- **0.9.0:** `tool/`, o estágio 2 (o `cgen` em keel compilando a si mesmo) e o
  congelamento. Aqui o `transform` já saiu, ou sai.
- **1.0.0:** o lançamento: site em `github.io`, a documentação inteira em inglês, o
  `cgen` todo em keel. Plano próprio, fora deste.

**O critério de aceite não é o C do `cgen` ser igual entre os estágios** (keel gera
um C naturalmente diferente do escrito à mão), e sim: cada estágio, compilando o
`golden/`, gera exatamente o `expected/` escrito à mão, nos dois perfis, e passa a
mesma suíte e o alvo `asan`.

**Medido e adiado** (gatilho: uma aplicação real que reclame): a tabela de símbolos
linear (`k_symtab_lookup`, parser-design §2.1; cresce ×3 por duplicação a partir de
uns 4 mil símbolos), a reserva por token de `KAstNode` e `KSymbol`, e o limite de
arena só em tempo de compilação. A solução provável da tabela é um índice por
dispersão com o armazenamento dado pelo chamador, como já é o `decl_slots`; o
momento natural é a Fase 2 do plano, quando `symtab` for portado.

## Fora do escopo

O que foi recusado, com o motivo, está na seção "Recusadas" de
`design/possibilidades.md`. Reabrir exige o gatilho registrado lá.
