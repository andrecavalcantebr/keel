<!--
   FILE: README.md
   DESC: Achados das bibliotecas
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# Achados das bibliotecas

Este documento não é normativo. É o canal dos achados que vêm das bibliotecas
que usam keel (`../hull`: `coll`, `str`, `matrix`, `tensor`) e dos usos locais do
próprio André. Quem abre uma issue no GitHub é quem está fora do repositório;
aqui ficam os casos locais, que não precisam passar por lá.

As bibliotecas são independentes de propósito (`ROADMAP.md`, §3). O que elas
trazem para este repositório é **relatório de bug**: o cgen travou, gerou C
errado, deu um diagnóstico enganoso, ou a spec disse uma coisa e fez outra. Não
trazem pedido de módulo nem de funcionalidade; isso é futuro e tem o caminho
do `ROADMAP.md`, §4.

## Quando um achado entra aqui

Só se reproduzir como **bug do cgen** ou **lacuna ou erro da spec**, com um
repro mínimo. Fica de fora, e permanece no repositório da biblioteca:

- documentação da biblioteca desatualizada em relação ao próprio manifesto;
- o que já é fronteira documentada da linguagem (limites de `implementation-limit`
  anunciados, o que a spec recusa de propósito);
- pedido de módulo ou de construção nova.

Um relato que **não** reproduz também vale registro, com o veredito
"não reproduzido" e a versão em que se tentou, porque impede que a mesma
hipótese seja investigada duas vezes.

## O que o relato leva

É o mesmo que os formulários de issue pedem (`.github/ISSUE_TEMPLATE/bug.yml`),
para que um relato local possa virar issue sem retrabalho:

1. **Versão:** a saída completa de `cgen --cgen-version`. Ela traz `commit`,
   `date` e `cc`, e é o que separa um build de desenvolvimento do lançamento.
2. **O `.k` mínimo** que reproduz, com os módulos que ele importa.
3. **O comando** completo (`cgen ...`).
4. **O esperado e o observado:** a saída do cgen, ou o erro do compilador C
   sobre o C gerado.
5. **Ambiente:** sistema e compilador C que compilou o gerado.

O relato mora no repositório da biblioteca (um `.md` com o repro ao lado, como
`coll/docs/achados/` ou `maths/BUG-CGEN-DIMENSOES.md`). Aqui só entra
uma linha no registro abaixo, apontando para ele.

## O que acontece com um achado

Um achado confirmado vira **caso no `golden/`** (ou teste em `test/cgen/`)
**antes** do conserto, com o esperado escrito à mão, e só depois o cgen é
consertado (`AGENTS.md`, regras de trabalho). Se o conserto pede mudar um
normativo, vale a regra de sempre: discussão, texto proposto, "sim" do André, e
a marca *(desde X.Y.Z)* com a linha no `CHANGELOG.md`. O registro guarda o caso
do golden ou o commit, e a versão em que saiu.

## Abertos, à espera de decisão

### H. Um tipo e um contêiner dele por valor no mesmo módulo

2026-12-25, porte do cgen. O C gerado não compila, e o cgen não avisa:

```keel
module st;
import keel.buffer as buffer;
pub typedef struct { int a; } KLex;
pub typedef struct KTree { buffer.buffer KLex toks; int n; } KTree;
```

```plain
keel/buffer.k:19:55: error: unknown type name 'st_KLex'
```

- **Causa.** `st.type.h` inclui `keel_buffer_st_KLex.type.h`, que inclui de volta
  o `st.type.h`, já guardado. Não é `layout-cycle`: `buffer` guarda um `T *`.
- **O que decidir.** O backend (§4.4, regra 3; §4.3.2, regra 2) manda escrever só
  a declaração adiantada do tipo que aparece por ponteiro. O cgen inclui o
  `.type.h` dele, e o `expected/` do golden 101 também
  (`coll_stack_stock_Item.type.h`). Seguir a regra muda o emissor e o golden.
- **Contorno.** O tipo em um módulo e o contêiner em outro.

### I. Os verbos de leitura de `keel.buffer` não aceitam contêiner `const`

2026-12-25, porte do cgen.

- **O que acontece.** `length`, `get`, `ptr` e os outros recebem `buffer *`. Quem
  chega ao contêiner por um caminho `const` (`const KAst *a`, `a->tokens`) não os
  chama sem perder o qualificador. `keel.arena` já escreve `const arena *a` em
  `mark`, `length` e `capacity`.
- **O que decidir.** É escolha da base (`base/keel/buffer.k`), e não bug do cgen.
- **Contorno.** O motor faz um cast na ponte `engine/storage_types.h`.

## Registro

| Data | Origem | Achado | Veredito | Resultado |
| --- | --- | --- | --- | --- |
| 2026-11-06 | `keel_maths` | argumento de tipo apagado que precisa de renome (T40-T44) | bug | `type-arg-foreign`, spec §4.4, regra 20 |
| 2026-11-07 | `keel_libs` | `const` perdido em genérico aninhado | bug | caso 067 |
| 2026-11-07 | `keel_libs` | `parallel` sobre vista passada por valor | bug | caso 068 |
| 2026-11-09 | `keel_maths` | dimensões permutadas no retorno de módulo `dim`-genérico (`BUG-CGEN-DIMENSOES.md`) | bug | caso 070 |
| 2026-11-13 | `keel_coll` | função sobre protocolo com tipo concreto instância de outro módulo | bug | caso 071, 0.2.0 |
| 2026-11-13 | `keel_coll` | função sobre protocolo `pub` sem `inline`: aceita e falha só no link | lacuna da spec | caso 072, §4.14 regra 8, 0.2.0 |
| 2026-11-14 | `keel_coll` | `keel.slice const T` perde o `const` em módulo genérico (`docs/achados/`, item 1) | não reproduzido | repro em 0.1.2 e 0.2.0; sem ação |
| 2026-11-15 | `keel_coll` | A1: `slice const T` com `T` struct emite o tipo `const_<módulo>_<struct>`, inexistente (`docs/achados/slice_const_struct/`) | bug | `test/cgen/cli/slice_const_struct.sh`, 0.3.0 |
| 2026-11-15 | `keel_coll` | A4: tipo de modificador de outro módulo genérico (`pair.pair K V`) como retorno não é emitido (`cgen_limites/src/r3/`) | bug | `test/cgen/cli/generic_companion_return.sh`, 0.3.0 (dois defeitos: include da instância e alvo de tipo com binders) |
| 2026-11-15 | `keel_coll` | A6: parâmetro de ponteiro de função repassado como argumento recebe `&` (`cgen_limites/src/r5_fnptr_arg.k`) | bug | caso 073, 0.3.0 |
| 2026-11-15 | `keel_coll` | A8: modificador com `dim` usado sem a dimensão passa pelo cgen e falha no `cc` (`cgen_limites/src/r8/`) | bug (diagnóstico ausente) | `modifier-dimension-count`, spec §4.3 e §6.2, 0.3.0 |
| 2026-11-15 | `keel_coll` | A5, A7, A9: `implementation-limit` sem posição nem construção (`array` com expressão na dimensão passado a `arena.from_array`; `walk` sobre módulo com `dim`) | bug (contraria `cgen-tool-spec.md` §diagnósticos) | A5: caso 074 (a dimensão `1<<10` passa a ser aceita); A7 e A9: `file:line:col` e a construção na mensagem, `test/cgen/cli/emit_refusal_site.sh`, 0.3.0 |
| 2026-11-15 | `keel_coll` | A2: o cgen emite toda função `inline` da instância, usada ou não | não é bug (decisão da spec: a instância sai por inteiro, `keel-c-backend.md`) | pedido de emissão sob demanda é funcionalidade, `ROADMAP` §4 |
| 2026-11-15 | `keel_coll` | A3: módulo genérico companheiro não infere o tipo do argumento (`from-without-target`) | não é bug (o tipo vem do alvo, spec §4.4) | possível lacuna de documentação |
| 2026-11-15 | `keel_coll` | A10: `extent` com coluna de tipo genérico em módulo genérico | sem repro | pista, não investigada |
| 2026-11-15 | `keel_coll` | A11: contrato de `keel.slice` (`next` sem `NULL`, `partition` por passo) difere do da biblioteca | não é bug | documentação da base |
| 2026-11-15 | `keel_coll` | B6: comparador como parâmetro de instanciação (`instance coll.set i32 by cmp`) | funcionalidade, adiada | sem ação agora; é o caminho do comparador (Rota A) e substitui o molde para esse caso; só com caso real que `==`/`<` direto e a coluna-índice (struct como `extent`) não cubram |
| 2026-11-15 | `keel_coll` | D: `always_inline` emitido pelo cgen para o gcc devirtualizar `p->eq` | recusado | a linguagem fica flexível para alvos embarcados (RISC-V, LLVM); nada de heurística de um `cc` no C gerado. A biblioteca usa `==`/`<` direto e chave escalar |
| 2026-11-15 | `keel_coll` | B5: o gcc não propaga `p->eq` através de `init`/`put` no C gerado | não é bug do cgen: o gcc não inlina o `init` cedo, e o `init` deixa um caminho com `eq` nulo (vale para `u32`, não só struct) | repro e causa em `keel_coll/docs/achados/comparador_conhecido/` (`t_causa.c`); decisão de desenho em B6 |
| 2026-11-19 | `xprk` | `alias.Set.VALOR` de outro módulo resolvia só até o tipo do conjunto e deixava `.VALOR` para o `cc` recusar (`docs/achados/tags-qualificados-entre-modulos/`, §1) | bug | caso 075, 0.3.0 |
| 2026-11-19 | `xprk` | `import M;` sem alias não resolvia nenhuma forma do nome do módulo nos usos qualificados (`docs/achados/tags-qualificados-entre-modulos/`, §2) | bug + lacuna da spec | spec §4.1 regra 5, caso 077, 0.3.0 |
| 2026-11-19 | `xprk` | `types` não injetava o nome de um conjunto `tags` do módulo importado (`docs/achados/tags-qualificados-entre-modulos/`, §3) | bug + lacuna da spec (o rationale já afirmava a regra) | spec §4.1 regra 6, caso 076, 0.3.0 |
| 2026-11-19 | `keel` (a própria base) | `foreach` e `walk` sobre contêiner de módulo com `dim` (`bitbuffer(4) u8`) recusados: o emissor lia o tipo pelo último `(` do detalhe da ilha. Fecha o A7 de verdade, que a 0.3.0 só fizera dizer a posição | bug | caso 078 e `test/cgen/cli/emit_refusal_site.sh`, 0.4.0 |
| 2026-11-19 | `keel` (a própria base) | `x[a..b]` sobre modificador de módulo com `dim` não era reconhecido (passava ao `cc`: `too many decimal points`), embora o `range-index` use uma dimensão (spec §4.5) | bug | caso 078, 0.4.0 |
| 2026-11-19 | `keel` (a própria base) | função da parte fixa de um módulo genérico (que não cita parâmetro nem modificador, regra 20 da §4.3) não é alcançável: chamada qualificada de fora dá `from-without-target`, e de dentro da instância sai com o nome cru e sem o `include` | bug | caso 080, 0.4.0 |
| 2026-11-19 | `keel` (a própria base) | `static_assert` no topo de módulo genérico que cita `W` ou `T`: `implementation-limit` sem posição (o nó não é "carregado" na instância) | bug | caso 080, 0.4.0 |
| 2026-11-19 | `keel` (a própria base) | `buffer.from(v, n)` e `bitbuffer.from(v, n)` com `v` um `array`: o cgen acrescenta `&` e o `cc` avisa de tipo de ponteiro | comportamento da spec (o primeiro argumento de um verbo de construção é lido como contêiner) | escrever `&v[0]`; a spec §5.3 diz `buffer.of(v)` para `array` |
| 2026-11-20 | xprk | conjunto `tags` com 17 ou mais itens não parseia (`unexpected-token` no início da declaração) | bug | limite de 16 itens do parser, agora 128; acima disso, `tags-limit-exceeded` com o limite na mensagem; `test/cgen/cli/tags_many.sh`; 0.4.0 |
| 2026-11-20 | `keel` (revisão da distribuição de bibliotecas) | `.a`, `.so`, `-l`, `-L` e `-Wl,` na linha iam antes dos `.c` gerados: `undefined reference` na ligação | bug | os `.c` gerados vêm antes das entradas de ligação do usuário; `test/cgen/cli/link_order.sh`; manual §7.6; 0.4.0 |
| 2026-11-22 | xprk | declaração com 30 ou mais referências a `tags` (tabela `pub array`): `a source line needs more than MAX_EDITS = 32 edits` | bug (o limite vinha do tamanho da declaração, não da linha) | caso 081 do golden; `k_em_emit_extern` calcula as edições fora dos inicializadores e `MAX_EDITS` deriva de `LINE_CAP`; 0.4.0 |
| 2026-11-23 | auditoria de limites | o nome gerado tem três limites e três diagnósticos | estudo | [E01](E01-nome-gerado-tres-limites.md) |
| 2026-11-23 | auditoria de limites | o `implementation-limit` fala sempre a mesma frase, sem valor nem configuração | estudo, fechado em 0.4.0 | [E02](E02-implementation-limit-generico.md) |
| 2026-11-23 | auditoria de limites (medição) | `extent` com 5 grupos sai sem diagnóstico; mensagens enganosas; tempo quadrático; arena antes dos tetos | bug + estudo; 0.4.0: extent, mensagens, cobertura e arena padrão de 128 MiB; aberto: tempo quadrático | [E03](E03-recusas-silenciosas-e-escala.md) |
| 2026-11-27 | keel_libs 0.4.1 | A1-A9, N1, N2: instâncias, `-Werror`, binder do `walk`, `typedef` genérico | bug; fechados na 0.4.2 | [E04](E04-achados-da-keel-libs-0-4-2.md) |
| 2026-11-23 | `keel_libs/str` (`keel_achados.md` A1) | `outcome T`, com `T` um `typedef` de outro módulo, gera um `.type.h` sem o include do módulo de `T` (`unknown type name`) | bug reproduzido na 0.4.0-dev (`/tmp/ka2/r1`) | fechado: golden 083, 0.4.0 |
| 2026-11-23 | `keel_libs/str` (A2) | `typedef buffer u8 text;` passa pelo cgen como C cru; o nome não é contêiner | bug: `decl-typedef` aceita `specifier` (`known-type`), e o cgen o lia como C opaco | fechado: golden 085, 0.4.0 |
| 2026-11-23 | `keel_libs/str` (A3) | verbo de módulo genérico com dois modificadores: `two.run(d, 0)` sai `two_run`, símbolo que não existe | bug reproduzido (`/tmp/ka2/r3`) | fechado: golden 084, 0.4.0 |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | A1: declaração de escopo de arquivo com nome de palavra de keel (ex. `typedef i32 pub;`) seguida de função homônima (`pub inline i32 value(...)`) empilha dois edits no mesmo offset; a subtração vira `SIZE_MAX` e `k_em_copy_edited` lê além do fim da fonte dentro da arena, contida só por acaso pelo `LINE_CAP` — que sai como diagnóstico errado na linha seguinte | bug, alta severidade | fechado, 0.4.1: `k_em_decl_edits` (decls.c) não revarre o token de visibilidade como referência; `k_em_copy_edited` (lines.c) recusa se um edit vier antes de `pos`; `test/cgen/cli/keel_word_as_name.sh`. Sem mudança normativa: a palavra continua legal como nome, só com o aviso |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | A2: `constexpr i32 BIAS priv = 2;` (palavra de keel antes do `=`) é aceito pelo parser (`constexpr-name-missing` só exclui palavras reservadas de C) e a constante some do C gerado em silêncio, rc=0 | causa real **não é** palavra de keel (reproduz igual com `constexpr i32 BIAS zzz = 2;`, qualquer identificador); é ambiguidade geral do tipo opaco de `constexpr` com mais de um candidato a nome; e não é totalmente silencioso — com `--stop-after=gen` sim, mas a build completa falha no `cc` (confuso, sem posição do keel). Não se aplica a proibir palavra de keel como nome | fechado, 0.4.1: `constexpr-name-missing` *(desde 0.4.1)* também recusa um segundo token que não é palavra C no tipo, antes do nome (spec §4.2); `test/cgen/diag/decls/d.k` |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | A6: protótipo com uma função por várias linhas, texto total acima de 1024 bytes (cada linha curta), é recusado com `LINE_CAP` falso — o teto é por declaração, a mensagem diz que é por linha | bug, média severidade | fechado, 0.4.1: `k_em_emit_proto` (decls.c) emite as linhas antes da que fecha os parâmetros uma a uma (`k_em_emit_range`), como um corpo; só a última, com o `)`, ainda vai de uma vez; `test/cgen/cli/multiline_prototype.sh` |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | A3, A4, A4b: tempo quadrático com splices numa mesma linha lógica (`k_em_comment_edits` sempre recomeça do início do intervalo); tempo superquadrático com o número de declarações (buscas lineares em `k_em_declared_at`, `k_collect_instances`, `symtab`); dentro de uma função, ~20 analisadores revarrem o corpo inteiro por linha emitida | bug de desempenho, média severidade | fechado, 0.4.1: A3 — `k_em_comment_edits` retoma de onde a linha anterior parou (`Emit.cmt_gap`); A4b — cada analisador do corpo é sondado uma vez por função e os ociosos são pulados (`emit.c`; `-DCGEN_CHECK_IDLE` prova a premissa), e os laços de `decls.c`/`uses.c` começam no primeiro token da linha; A4 — índice de nomes `KAst.decl_slots` e laços de nós com piso e parada (`k_em_nodes_from`). **Resta** a tabela de símbolos linear (parser-design §2.1; solução provável: índice por dispersão com armazenamento do chamador), adiada até uma aplicação real reclamar (ROADMAP §5.1); `test/cgen/cli/{splice,function,decl}_scale.sh` |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | A5: `tool.c` reserva ~536 B por token em cinco tabelas da arena, quando quatro deveriam ser por declaração/instância/ilha; teto de ~250 mil tokens (~1 MB de fonte), ajustável só recompilando (`CGEN_ARENA_CAPACITY`) | bug de dimensionamento, média severidade | fechado, 0.4.1: a tabela de instâncias (52% da reserva) recebe a cauda da arena e fica só com o que usou (`cgen_tail_reserve`); arena padrão 256 MiB; teto de ~900 mil tokens. Não feito: limite em tempo de execução (interface nova, `cgen-tool-spec.md`), dimensionar `KAstNode`/`KSymbol` por declaração; `test/cgen/cli/arena_tail.sh` |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | S1: o `cgen` é compilado contra a base *bootstrap* sem `KEEL_CHECK`, e a arena num único `malloc` de 128 MiB deixa o ASan comum cego a estouros entre tabelas — foi o redzone intra-arena (apêndice B do relatório) que trouxe A1 à luz, depois de duas rodadas anteriores sem achá-lo | achado metodológico + bug de cobertura, média severidade | fechado, 0.4.1: `make -C tools/cgen asan` (ASan + UBSan, redzones na arena, índices checados no bootstrap); os testes aceitam `CGEN_BIN` |
| 2026-11-25 | `keel` (revisão de código, 3ª rodada) | S2 (estáticos de arquivo no motor, `[persiste-02]`), X1 (três defeitos em `tools/transform` sob ASan), X2 (nomes previsíveis em `/tmp` em 3 scripts), X3 (`install-zed.sh` faz `git add -A` num destino que já pode ser repositório), X4 (`gdb/keel_gdb.py` levanta exceção em linha malformada), Q1–Q13 (clareza/objetividade), M1–M4 (modularidade), H1 (higiene: `gen/`, `skills/` e placeholder vazio não rastreados na raiz) | baixa severidade, registro | aberto; `achados/analise-qualidade-codigo-compilador-03.md` §3.8–§6 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`, re-verificação contra 0.4.0 fechada) | A1: módulo genérico com dois modificadores instanciados — função cujos parâmetros só citam `T` (ex. um construtor) é emitida no header de **cada** instância, com o modificador trocado; com campos diferentes, C inválido | bug | aberto; repro em `keel_libs/keel_achados.md` §A1; é o que ainda separa `rows` de `kernel` em `matrix` |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A2: `-Wno-<nome>` e `-Werror` não têm efeito sobre os diagnósticos do keel (`return-may-escape`, `injected-names`, `instance-field-access`, `keel-name-shadowed`), contra o manual §7.7; `--cgen-help` não lista as duas opções | bug (contradiz o manual) | aberto; `keel_libs/keel_achados.md` §A2 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A3: parâmetro de modificador sem argumento de tipo (`m *t`, faltando `m u32 *t`) não é diagnosticado: vira C cru que o `cc` recusa, ou um `implementation-limit` longe da causa com `walk` | bug (diagnóstico ausente) | aberto; `keel_libs/keel_achados.md` §A3 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A4: `walk` com tipo injetado por `types` sem alias não é qualificado no binder (`cursor` em vez de `c_m_cursor`), embora o `info` `injected-names` anuncie o nome como usável sem qualificação | bug | aberto; `keel_libs/keel_achados.md` §A4 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A5: `keel-name-shadowed` falso positivo quando um alias de import qualifica o tipo no binder do `walk` (`mm.cursor c`); o mesmo alias numa declaração ou parâmetro não avisa | bug (falso positivo) | aberto; `keel_libs/keel_achados.md` §A5 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A6: parâmetro `type T` não usado no corpo gera parâmetros ocultos (`keel__T_size`, `keel__T_align`) sem uso no C emitido; com `-Wall -Wextra -Werror`, programa válido não compila | bug | aberto; `keel_libs/keel_achados.md` §A6 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A7: `dim` de dez dígitos é recusado por `[nonconstant-dim]` com o texto "write a decimal literal", que é exatamente o que se escreveu; nove dígitos passam, e o limite não está na tabela do manual | bug (mensagem e/ou limite) | aberto; `keel_libs/keel_achados.md` §A7 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`) | A8: `implementation-limit` de instância ("the emitter does not cover this instance yet") chega sem posição no `.k`, ao contrário dos demais `implementation-limit` desta versão | bug (diagnóstico incompleto) | aberto; `keel_libs/keel_achados.md` §A8 |
| 2026-11-25 | `keel_libs` (`keel_achados.md`, observação 2) | a gramática registrada (`keel-llm-context.md`) diz que o segundo binder do `walk` é opcional (`binder [ ',' binder ]`), mas o compilador recusa com `[walk-without-cursor]` quando só um é escrito | lacuna entre gramática documentada e implementação (a confirmar qual lado está certo) | aberto; `keel_libs/keel_achados.md`, observação 2 |
| 2026-11-29 | `xprk` (`keel-achados.md`, item 4) | chamada comum a função chamada `match` saía sem o prefixo do módulo e falhava na ligação | bug reproduzido na 0.4.3 | corrigido na branch `0.5.0`; `test/cgen/cli/keel_word_as_name.sh` |
| 2026-11-29 | `keel_libs` (`Achados/coll/typedef_generic/`) | `strview` usado como argumento genérico perdia o nome do alias, inclusive na chave de `coll.map` | bug | corrigido na branch `0.5.0`; preserva o argumento escrito na instância |
| 2026-11-29 | `keel_libs` (`Achados/coll/array_param_instance/`) | um parâmetro `array` de elemento concreto selecionava a instância no lugar do alvo em módulo com `dim` | bug | corrigido na branch `0.5.0`; a seleção pelo elemento exige um parâmetro de tipo do módulo |
| 2026-11-29 | `keel_libs` (`Achados/coll/extent_generic/`) | `extent` com coluna de tipo genérico bloqueava a emissão da instância | bug | corrigido na branch `0.5.0`; emite a declaração e os acessores com o tipo e o nome da instância |
| 2026-11-29 | `keel_libs` (`Achados/coll/sort_builtin_type/`) | grafia de tipo escalar selecionado por chamada podia aparecer como bytes nulos no C | bug | corrigido na branch `0.5.0`; a grafia acompanha o tipo ao copiar a dependência |
| 2026-11-30 | [`keel_libs`, matrix](../../hull/Achados/keel_achados.md#o-que-o-cgen-050-emite-no-caso-bidimensional) | o binder da dimensão zero era emitido antes dos colchetes seguintes | bug | `test/cgen/cli/generic_library_repros.sh`, branch `0.6.0` |
| 2026-11-30 | [`keel_libs`, str](../../hull/Achados/keel_achados.md) | instâncias de `outcome` divergiam para um typedef e seu tipo subjacente, e a seleção a partir de um retorno aninhado perdia `const` | bug | `test/cgen/cli/generic_library_repros.sh`, branch `0.6.0` |
| 2026-11-30 | [`keel_libs`, str](../../hull/Achados/keel_achados.md) | `fmt_vararg`: um argumento de ponteiro (`const char *text`) passado a um parâmetro `...` C saía dereferenciado (`strbuf_fmt(&s, "%s", *text)`); o GCC aceita e o `vsnprintf` recebe o byte como ponteiro — falha em execução, não em compilação | bug | `isl_params_of` (parser_islands.c) contava o `...` da gramática (spec §4, `params`) como um parâmetro de verdade, de base vazia e não-ponteiro; a regra 5 (spec §4.4, item 5) então "adaptava" todo argumento de ponteiro passado depois dos parâmetros fixos. Agora `...` não gera `Param`, e `isl_find_verb` aceita `argc > n` só quando a declaração é variádica; `test/cgen/cli/vararg_call_argument.sh`, branch `0.6.0` |
| 2026-12-10 | `keel_libs` (`Achados/coll/map_get_strview/`) | `map.get(m, key)` com chave `strview` recusada com `element-copy-in-get-set` citando a chave, embora o valor seja `i32` | bug | a checagem lia o primeiro argumento de tipo do receptor como o elemento copiado (certo para `buffer T`/`slice T`, errado para `map K V`); agora vale o tipo que `get` devolve ou que `set` guarda, desde que seja um dos argumentos da instância (`isl_copied_modifier_arg`, parser_islands_types.c); `test/cgen/cli/get_set_element_copy.sh`, branch `0.6.0` |
| 2026-12-10 | `keel_libs` (`Achados/tensor/grid_two_modifiers/`) | `box { index origin; ... }` em módulo `dim` com dois modificadores: o campo saía `two_box_2 origin;` (tipo incompleto) e o `.type.h` não incluía o do irmão | bug | dois defeitos: `isl_kt_from_home_inner` devolvia cópia da própria instância para qualquer modificador do módulo (agora `kt_sibling`, que troca só a parte do modificador no símbolo), e `emit_type_header` não incluía o `.type.h` do irmão (por valor) nem o declarava adiante (por ponteiro) — `sibling_refs`; `test/cgen/cli/sibling_modifier_field.sh`, branch `0.6.0`. Fica de fora: verbo cuja assinatura cita dois modificadores do módulo (`point(link *, index *)`) segue não emitido por `k_em_other_modifier` |
| 2026-12-10 | `keel_libs` (`Achados/matrix/partition_escape/` e os contratos `gap_*` de `matrix/tests/contracts/`) | `matrix.borrow(slice.of(local))` seguido de `partition` e devolvido: aceito, sem `region-escape`; o mesmo para a vista aninhada antes de `arena.reset` | lacuna da spec (dois furos do rastreio) | (1) `slice.of` não tinha papéis; (2) argumento que era chamada não propagava a procedência. Spec §4.12 regra 18, §4.14 regra 11, §5.3 (`child C.view of(parent Sliceable C x)`), desde 0.6.0; `test/cgen/diag/provenance-nested/`; golden 025 ganhou os papéis. Dos cinco contratos, quatro passam a ser recusados (`partition_escape`, `nested_array_escape`, `nested_reset`, `nested_slice_reset`); `gap_descriptor_copy` (alias `b = a`) segue aceito: o rastreio é lexical, limite assumido |
| 2026-12-10 | `keel_libs` (`coll/tests/contracts/borrow_after_reinit/`) | `list.init(s, ...)` refeito depois de `p = list.ptr(s, 0)`: `return *p` aceito, embora `p` aponte para o armazenamento antigo | lacuna da spec (um só papel por posição) | spec §4.12 regra 19 (um papel de cada eixo na mesma posição: `child invalidates`), §5.1 regra 10, desde 0.6.0; `test/cgen/diag/roles-two/`; `arena.from_array`, `arena.from_parent` e `pool.from_arena` o escrevem. Na `coll`, os `init` precisam de `child invalidates` (testado em cópia: o probe passa a ser recusado e os 81 casos seguem). `alias_after_remove` segue aceito (alias) |
| 2026-12-10 | `keel_libs` (`matrix/tests/contracts/gap_descriptor_copy.k`, `coll/tests/contracts/alias_after_remove/`) | cópia direta de descritor (`alias = a;`) usada depois de `reset`/`remove` da origem: aceita, a análise não seguia aliases | lacuna da spec | spec §4.12 regra 20 (desde 0.6.0): `x = y;` e `T x = y;` fazem de `x` filho de `y`; reatribuir `y` mantém `x` preso à origem antiga. `test/cgen/diag/provenance-alias/`; golden 088 passou a esconder a cópia com `(p)` para exercitar a geração em execução. Segue fora: campo, elemento, `(y)` e cópia por função sem papéis |
| 2026-12-10 | porte do cgen (sondagem da Fase 0, item 4) | `typedef struct { int a; } T;` seguido de `instance buffer.buffer T;` no mesmo módulo: `implementation-limit` sem posição ("the emitter does not cover this module's constructions yet"). Com a mesma `T` usada numa assinatura (`pub int f(buffer.buffer T *b)`) compila. O golden só instancia sobre primitivos (007, 051) | bug do emissor (a spec §4.9 não exige módulo de pura colocação): fechado na `0.6.0`; o `.c` traz o código próprio e depois os corpos colocados | caso 101 |
| 2026-12-10 | porte do cgen (sondagem da Fase 0, item 4) | **B.** Um tipo vindo de `import_c` como argumento de modificador genérico (`import_c "lx.h"; pub int f(buffer.buffer CLex *b) { return (int)buffer.length(b); }`, com `typedef struct {int a;} CLex;` em `lx.h`) não forma instância e sai como C quebrado, **sem diagnóstico**: `int f(keel_buffer CLex *b) { return (int)buffer.length(b); }`. O `instance` de topo com o mesmo tipo dá `instance-not-modifier`. A emissão nunca devia traduzir mal (o que não cobre é `implementation-limit`) | fechado: `unknown-argument-type` (spec §4.2, desde 0.6.0); o tipo precisa ser declarado em keel com `typedef` | caso `unknown-argument-type` em `test/cgen/diag` |
| 2026-12-11 | porte do cgen (lexer) | **C.** Uma tabela `static` cujo elemento é um `struct` anônimo escrito no lugar (`static const struct { const char *word; int kind; } words[] = {{"if",1}};`), válida em C, faz o `cgen` recusar o módulo inteiro com `implementation-limit` sem posição nem nome do construto (`the emitter does not cover this module's constructions yet`). Achada por bisseção; o contorno é dar nome ao `struct` com `typedef`. Repro: o `t.k` acima, em módulo `t`, com uma função `pub` que lê a tabela | **esclarecido em 2026-12-11** (André): C anônimo é válido, mas fora de `extern_c` o arquivo `.k` não é o mar de C: o parser lê a declaração como keel (`var`) e não a repassa. O C verbatim vai em `priv extern_c { }`, que o cgen repassa intacto. O cgen agora recusa a forma com posição e a dica (`priv extern_c` ou `typedef`), em vez de sem posição. Teste `test/cgen/cli/findings_c_e_f.sh` | — |
| 2026-12-11 | porte do cgen (ast) | **D.** Um wrapper que só devolve a chamada de uma função keel de outro módulo, `import lexer; priv KToken wrap(KLexer *lx, TKPpKind *pp) { return lexer.next(lx, pp); }`, dá `role-missing` ("the body returns something that comes from `lx`": exige `parent` em `lx` e `child` no retorno), embora `lexer.next`, definida sem papéis, passe sem eles no módulo dela. O mesmo corpo com `int *`, com `keel_slice_char` ou com chamada no mesmo módulo não reproduz. Repro em `tools/agents/reports/L2-names-instances-ast.md` | **não é bug do cgen (2026-12-11)**: `lexer.next` tem nome `next` e aridade 2, como o verbo `next` do protocolo `walk` do prelúdio (`child elem *next(parent C *x, cursor *c)`); sem papéis escritos, ele **herda** os do protocolo (§5.1, regra 10), e então a regra 16 da §4.12 pede `parent`/`child` no wrapper. Renomear a função (`advance`) faz o erro sumir. **Decisão do André (2026-12-11):** o diagnóstico fica, e um hint explicativo (os papéis vieram do protocolo `walk` por nome e aridade) é bem-vindo. O fundo é que a conformidade estrutural assume o protocolo mesmo quando o usuário não quer; é um argumento forte para o protocolo nominal numa versão futura (ver a ideia pendente de traits/nominal, v2). | — |
| 2026-12-11 | porte do cgen (emissor) | **E.** Um campo-vetor de struct C passado como argumento a um parâmetro ponteiro do mesmo tipo-elemento sai com `&` na frente: `typedef struct {size_t a;} Sp; typedef struct {Sp dim[4];} Dd; priv bool f(Sp *o) {...} pub bool h(Dd *d) { return f(d->dim); }` gera `x_d_f(&d->dim)` (tipo `Sp (*)[4]`, o C recusa com `incompatible pointer type`). O `&` implícito da passagem de objeto a parâmetro ponteiro (spec §4.4) lê o campo como `Sp` e ignora o `[4]`. Escrever `d->dim[0]` contorna. Repro: o `d.k` acima | **fechado em 2026-12-11**: um membro vetor C (`Sp dim[4];`) deixa de ser lvalue no tipo da expressão: decai para ponteiro e não leva `&`; o membro simples segue com `&`. Teste `findings_c_e_f.sh` | — |
| 2026-12-11 | porte do cgen (emissor) | **F.** Um campo de `typedef struct` chamado `array` (`pub typedef struct { bool array; int n; } T;`) faz o `cgen` recusar o módulo com `implementation-limit` (`the emitter does not cover this construction yet (at pub)`); com outro nome (`arr`) passa. O corpo de um agregado é opaco (spec §2.3), e a palavra `array` dentro dele é só um nome de campo C. Repro: a linha acima num módulo `t` | **fechado em 2026-12-11**: `array` num `struct` só é o marcador no começo de um membro (depois de `{`, `;`, `pub` ou `priv`); `bool array;` é nome de campo C. Teste `findings_c_e_f.sh` | — |
| 2026-12-11 | porte do cgen (tool) | **G.** Uma macro de teste de recursos escrita num `.k` (`#define _POSIX_C_SOURCE 200809L`) sai no `.c` gerado depois de `#include "keel.type.h"`, que já inclui `<stdint.h>`; a glibc fixa as macros nesse ponto e `readlink`, `PATH_MAX`, `fdopen`, `lstat` e `fileno` ficam sem declaração. Em C a macro vai antes de qualquer `#include`. Repro: um módulo `t` com o `#define` no topo e uma chamada a `readlink` | **contornado**: `-D_POSIX_C_SOURCE=200809L` nos CFLAGS do Makefile, dos testes e do `dist` (decisão do André, 2026-12-11); **futuro (André, 2026-12-11):** o ideal é o keel repassar o `#define` na posição do C de origem, antes de qualquer `#include` quando for o caso; o emissor hoje monta dois includes (`.h` e `.type.h`) que precisam ser compostos com cuidado, então fica para estudar | — |

Os dois probes de `keel_maths` que esperavam falha (`symbolic_shape_use`,
`matrix_partition_protocol_call_gap`) compilam na 0.2.0: são os achados dos
casos 070 e da regra 8 fechados, e o `check_probes.py` da biblioteca deve
deixar de esperar o erro.
