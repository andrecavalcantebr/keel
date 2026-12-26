<!--
   FILE: CHANGELOG.md
   DESC: registro de mudanças
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# keel — registro de mudanças

Este arquivo registra, por versão, o que mudou na linguagem, no backend e na
ferramenta. Os quatro documentos normativos (`keel-spec.md`, `keel-rationale.md`,
`keel-c-backend.md`, `cgen-tool-spec.md`) descrevem a versão que o cabeçalho de
cada um diz. Uma regra, um diagnóstico ou uma opção que entrou ou mudou depois
da 0.1.2 leva a marca *(desde X.Y.Z)* no próprio texto; o que existia antes não
leva marca.

Este arquivo não é normativo. Em caso de dúvida, vale o normativo.

## 0.6.0 (em desenvolvimento)

**Linguagem** (`keel-spec.md`)

- §4.2: um modificador aplicado a um nome que não é tipo keel conhecido, como um
  tipo de `import_c` ou `extern_c`, é `unknown-argument-type`. Antes o cgen não
  reconhecia a declaração, deixava o trecho como C e emitia
  `keel_buffer CLex *b` com `buffer.length(b)` sem tradução, sem diagnóstico
  (achado B do porte do cgen). Para usar o tipo como argumento, declare-o em
  keel com `typedef`.

- §4.3, regra 21: um tipo do módulo não guarda por valor uma instância que precise
  de outro tipo do mesmo módulo já definido (`slice.slice kind` com `tags kind`,
  `outcome.outcome P` com `P` um `struct`). Diagnóstico novo: `instance-of-own-type`
  (erro). Os dois headers se incluiriam, e o C gerado não compilava, sem aviso. O hint
  dá a saída: o tipo num módulo próprio, ou o contêiner por ponteiro (achado H do
  porte do cgen).

- §4.4, regra 3: duas declarações do mesmo verbo na mesma aridade, ambas com
  corpo, são `duplicate-verb-arity` — a aridade é o único critério de
  sobrecarga, e a segunda nunca era alcançável; antes o cgen aceitava a fonte
  e as duas emitiam o mesmo nome C, que o compilador C recusava com
  `conflicting types` (achado `matrix/overload_c_name` da keel_libs).

- §4.12, regra 18 e Reconhecimento: uma chamada reconhecida escrita como
  argumento `parent` vale como temporário só da análise, e o produto da chamada
  externa depende do que o retorno `child` dela empresta. Antes o argumento
  que não era símbolo não estabelecia relação, e `matrix.borrow(slice.of(a))`
  perdia a dependência de `a` (achado `matrix/partition_escape` da keel_libs).
- §4.12, regra 19: uma posição pode escrever dois papéis, um de cada eixo
  (`child invalidates arena *a`); dois do mesmo eixo são `role-position`. A
  invalidação vale antes da relação, então refazer um objeto invalida o que já
  saiu dele. `arena.from_array`, `arena.from_parent` e `pool.from_arena` passam
  a escrevê-lo. A gramática não muda (já era `{ role }`). Antes, um papel
  seguinte era lido como parte do tipo, em silêncio (achado `borrow_after_reinit`
  da keel_libs/coll).
- §4.12, regra 20: `x = y;` e `T x = y;` com `y` símbolo conhecido fazem de `x`
  filho de `y`, com as dependências, a origem local e o estado inválido dele.
  Reatribuir `y` mantém `x` preso ao que `y` dependia. Antes a cópia direta era
  um alias invisível à análise (achado `gap_descriptor_copy` da keel_libs/matrix).
  O golden 088 escondia a cópia com `(p)` para continuar exercitando a geração em execução.
- §4.14, regra 11: a função sobre protocolo pode escrever papéis no parâmetro
  de protocolo e no retorno, e não herda os dos verbos que o corpo chama.
- §5.3: `slice.of` passa a `child C.view of(parent Sliceable C x)`. Devolver
  uma vista de `array` local é `region-escape`, e uma função que devolve
  `slice.of(s)` de um parâmetro passa a precisar de `parent` em `s` e `child`
  no retorno (`role-missing`, regra 16 da §4.12).

**Ferramenta** (`cgen`)

- A geração de um módulo com muitos usos de outros módulos deixou de crescer com o
  quadrado do tamanho: cada linha emitida classificava todos os usos da função.
  O `parser/islands.k` do cgen (7 mil linhas) passou de 2,8 s para 0,8 s (achado N).
- Um erro no corpo de um genérico que só os argumentos da instância mostram é
  diagnosticado, na linha do genérico: `slice.from(s->a, s->n)`, sem o tipo, dá
  `not-a-container-expression`, como num módulo comum. Antes chegava cru ao C (achado P).
- O índice vale sobre um elemento que é contêiner (`bb[0][1]`), sobre o resultado de uma
  chamada (`f(x)[1]`, `f(x)->v[1]`) e sobre o elemento de um vetor C de contêineres
  (`slice.slice i32 v[2]`, e `v[1][0]`). Os dois primeiros chegavam crus ao C, e o último
  dava `not-a-container-expression` (achados P e T).
- Os parâmetros de um ponteiro a função, num campo de `struct` ou de `modifier` e num
  `typedef`, são traduzidos: `u32 (*f)(geo.P *p);` chegava cru ao C (achado Q).
- `slice.slice Ok` com `pub struct Ok { … };` sem `typedef` escreve a tag na instância,
  `struct m_Ok *ptr`, como o backend mostra (§4.3.2, regra 9). Antes saía o nome nu, que
  o C não conhece (achado R).
- `foreach` e `walk` percorrem qualquer contêiner que a spec admite (§2.2), e não só
  uma variável: um campo por qualquer caminho (`x->in.v`), um elemento, uma vista
  (`v[1..]`) e uma chamada, avaliados uma vez, no temporário da §5.7 do backend.
  Percorrem também o tipo de outro módulo que declare os verbos sem ser modificador, e o
  contêiner declarado por um `typedef` com binder por ponteiro. Antes eram
  `implementation-limit` (achado K). Resta recusado o `array` guardado num campo.
- Dentro de um genérico, `s->v[0]` sobre um campo do próprio modificador chegava cru ao
  C (`subscripted value is neither array nor pointer`).
- O corpo de um `foreach` ou `walk` que começava na última linha de um cabeçalho
  quebrado em várias sumia do C gerado.
- O cgen passa a ser compilado contra a base que distribui (`base/keel`), gerada
  por ele mesmo, e `tools/transform`, que gerava uma base de apoio à parte, sai
  do repositório. Os índices do motor são checados pela base também no release.
  Em `lib/src` da distribuição não há mais `gen/`: a base vem em `gen-k/`. A
  descrição de `lib/src` (`cgen-tool-spec.md`, §8) diz o que ele traz hoje.

- A chamada a um verbo cujo parâmetro `parent` escreve os `dim` do próprio
  módulo em parênteses, em alguma ordem (`parent mat(C,R) T fonte`), seleciona
  a instância cuja permutação desses binders coincide com os do argumento, e
  não mais a instância do argumento em si — a seleção ignorava a permutação
  escrita e despachava para a instância errada, que o compilador C recusava
  com `incompatible type for argument` (achado `matrix/swapped_source` da
  keel_libs).

- Um módulo que coloca uma instância (`instance`, spec §4.9) e também declara
  coisas suas deixa de ser recusado com `implementation-limit` sem posição: o
  emissor só aceitava módulo de pura colocação (`module`, `import` e `instance`
  e nada mais), embora a spec peça apenas que algum módulo do programa
  coloque os corpos. O `.c` do módulo traz o código próprio e, depois, os
  corpos `pub` sem `inline` colocados; os `.h` das instâncias colocadas
  entram nos `#include` mesmo que o código próprio não as use (golden 101;
  achado A do porte do cgen, ver `design/cgen-em-keel-logbook.md`). Sem
  mudança normativa.

- Três correções do emissor, achadas no porte do cgen (achados C, E e F em
  `achados/README.md`; teste `test/cgen/cli/findings_c_e_f.sh`), sem mudança
  normativa: uma variável de tipo `struct` ou `union` anônimo é recusada com
  posição e nome (`implementation-limit` no declarador), em vez de sem
  posição; um membro vetor de `struct` C passado a um parâmetro ponteiro
  decai (`f(d->dim)`), em vez de sair com `&` (`f(&d->dim)`), que o
  compilador C recusava; e um campo chamado `array` (`bool array;`) deixa de
  ser lido como o marcador, que só vale no começo de um membro.

- `v[i]` antes de um operador pós-fixo designa o elemento, como a spec manda
  (§4.5, regra 1): `v[i].a` sai `(*ptr(v, i)).a`. Sem os parênteses, `v[i].a` não
  compilava, e `v[i][j]` sobre um contêiner de ponteiros **lia `v[i + j][0]`, sem
  aviso** (`test/cgen/cli/index_postfix.sh`).

- Um tipo que aparece só por ponteiro sai com a declaração adiantada
  (backend §4.3.2, regra 2). Na instância, ela substitui o `#include` do
  `.type.h` do módulo do tipo, e um módulo pode declarar um `struct` e guardar por
  valor um contêiner dele (achado H; golden 101). No `.type.h` do módulo, faltava
  para um campo `lib.P *p` ou `buffer.buffer i32 *b`. A `union` anônima de um
  `typedef` ganha a tag (backend §2.1, regra 6).

- `unknown-argument-type` alcança o modificador qualificado, aninhado ou com mais
  de um argumento, e os campos e `typedef` (achado J).

- Uma função que cita dois modificadores do próprio módulo é escrita uma vez, na
  instância do primeiro parâmetro; antes era chamada e não existia (achado L).

- `x->campo[i]` e `x->campo[a..b]` sobre um contêiner guardado num campo, por
  qualquer caminho de `.` e `->` (achado K, em parte).

- `cursor-type-mismatch` confere também o `begin` de um módulo que especializa os
  verbos (achado M).

- `typedef i32 (*fn)(i32);` declara `fn`, e não `i32`; `typedef X nome byref;` não
  leva mais a palavra `byref` ao C; e um campo ou `typedef` que começa por `const`
  ou `volatile` tem o tipo traduzido.

- O corpo sem `inline` de um genérico é traduzido, seja colocado por `instance`, seja
  por `--instance`; saía como estava escrito no `.k` (achado O). O `.c` inclui o `.h`
  do que esses corpos chamam, e o `--instance` escreve também as funções `priv` que
  eles usam (`test/cgen/cli/placed_body.sh`).

- `instance` coloca só o que nomeia. Um módulo com uma linha `instance` colocava
  também o corpo das outras instâncias que usava, e o link acusava símbolo duplicado.

- Dentro do corpo de um genérico: `slice.from(T, p, n)`, `foreach` e `walk` sobre um
  contêiner de `T` são traduzidos; a instância que só o corpo usa ganha os seus
  headers; e a construção que o emissor não cobre é recusada com
  `implementation-limit` na linha do genérico, em vez de ir crua ao C
  (`test/cgen/cli/generic_body.sh`).

- O `.h` inclui o `.h` do contêiner que um corpo `pub inline` só indexa ou percorre
  (backend §4.3.2, regra 3). Antes dependia da ordem alfabética dos módulos.

- O `typedef` de um escalar que aparece só por ponteiro é repetido na instância
  (backend §4.3.2, regra 2; `typedef u32 s3_Id;`), no lugar do `#include` do módulo que o declara: um módulo
  pode declarar `pub typedef u32 Id;` e guardar `slice.slice Id` por valor (achado H;
  golden 091).

- O argumento de um módulo com `dim` ou `tags` além de `type` chega ao `.type.h` da
  instância (`dm.s(4) geo.P`); o cgen errava a conta do parâmetro e não incluía o
  tipo.

- O bootstrap a partir da distribuição (`cgen-tool-spec.md`, §8): `lib/src` traz o
  `kgen.sh`, e o `gen-k/` distribuído é escrito pelo cgen da própria versão, de modo
  que um cgen reconstruído o reproduz byte a byte
  (`test/cgen/cli/dist_bootstrap.sh`).

- Os campos do modificador de um genérico trazem o tipo de outro módulo: por valor o
  `#include`, por ponteiro a declaração adiantada, e a instância citada só num campo
  passa a ser gerada (`arena.arena *owner`, `slice.slice u8 v`). Antes o C não
  conhecia o tipo; `pool.pool` num campo de `struct` não compilava. `array` marca
  também um campo de modificador, e o tipo do elemento de um campo `array` é
  traduzido (`test/cgen/cli/foreign_fields.sh`).

- O `.h` inclui o `.type.h` do agregado de outro módulo que um corpo `pub inline` lê
  por ponteiro: um campo, um parâmetro ou um local (backend §4.3.2, regra 3).

- `foreach`, `walk` e `parallel` sobre um contêiner `const` guardam o `const` no
  ponteiro temporário.

**Base** (`base/keel`)

- Os verbos que só leem recebem o contêiner `const`: `length`, `capacity`, `get`, `ptr`,
  `at`, `as_slice`, `begin`, `has_next`, `next`, `partition` e a fonte de `clone` em
  `keel.buffer`; os mesmos, no que há, e `bytes` em `keel.bitbuffer`; `ptr` e `at` em
  `keel.pool` (achado I; `test/cgen/cli/const_container.sh`). O `const` é do descritor,
  e não dos elementos: `ptr` ainda devolve `T *`, como em `keel.slice`. Quem já
  chamava esses verbos não muda nada.

## 0.5.0 (2026-11-29)

**Linguagem** (`keel-spec.md`)

- §4.1, regras 2 e 4: `static` em função ou variável de nível de módulo, sem
  `pub`, equivale a `priv`. Antes valia a regra 2 (sem visibilidade, `pub`) e o
  `.h` recebia um protótipo `static`, que avisa em `-Wunused-function` em toda
  unidade que o inclui (achado 3 do xprk). `pub static` e `static inline` sem
  visibilidade continuam erro. Função `static` sem `inline` nem visibilidade
  explícita recebe o aviso `static-without-visibility`.
- §5.1, regra 3, e §4.3, regra 15: um contêiner declarado pelo nome de um
  `typedef` tem o protocolo procurado pela cadeia dos nomes (o módulo do
  `typedef`, depois os seguintes, até a instância); o módulo que declara todos
  os verbos decide, o que declara só parte é `protocol-not-satisfied`, o que não
  declara nenhum deixa a busca descer. Vale para `walk`, `foreach`, `x[i]` e
  `x[a..b]`. Antes, `walk` sobre `strview` dava `implementation-limit` (achado 3
  da keel_libs).
- §2.5: o módulo escreve o próprio nome sobre função, variável e constante, e
  não só sobre tipos (`foo.helper(2)` dentro de `module foo;`; antes saía como
  estava e o C recusava).

**Backend** (`keel-c-backend.md`)

- §4.1, regra 11: a emissão escreve um único `static`. `priv static` saía
  `static static`, que o compilador C recusa.
- §5.11, regra 5: os verbos de `walk`, `foreach` e subscrito sobre um `typedef` são os do módulo que a cadeia escolheu.

**Ferramenta** (`cgen`)

- Resolve chamadas comuns a funções com nome contextual, como `match`, e
  preserva a construção homônima.
- Preserva o `typedef` como argumento de instância, inclusive na chave
  `strview` de `coll.map`, e conserva a grafia de tipos escalares
  selecionados em chamadas como `coll.sort` com `i32`.
- Seleciona a instância pelo alvo quando uma função de módulo com `dim`
  recebe um parâmetro `array` de elemento concreto.
- Emite `extent` com coluna de tipo genérico e os acessores da instância.

## 0.4.3 (2026-11-29)

**Ferramenta** (`cgen`)

- Resolve corretamente o tipo declarado por um módulo quando ambos têm o
  mesmo nome e inclui seu cabeçalho ao usar o tipo importado por subscrito
  (golden 100, C11 e C23).

## 0.4.2 (2026-11-27)

**Linguagem** (`keel-spec.md`)

- §4.3: o uso de um modificador de módulo com `type` leva um argumento de tipo
  para cada `type`. Diagnóstico novo: `modifier-argument-count` (erro). Antes,
  `m *t` passava pelo cgen como C cru e falhava no compilador C
  (`unknown type name`; achado A3 da keel_libs).
- §4.3, regra 15: em módulo genérico, `typedef` com corpo `struct`, `union` ou
  `enum` que menciona parâmetro passa a ser recusado. Diagnóstico novo:
  `typedef-aggregate-of-binder` (erro), cujo hint manda usar `modifier`. O
  `typedef` de tipo existente (`typedef T *Ref`, `typedef buffer u8 string`) não
  muda. O golden 059 passa a declarar `typedef T Elem` (achado N1 da keel_libs).

- §2.5: o módulo pode escrever o próprio qualificador sobre os próprios símbolos
  (`shapes.matrix(C, R)` dentro de `module shapes`). Era a regra implícita; o
  texto agora a diz. O cgen deixava `shapes.matrix(...)` passar como C cru
  (`unknown type name`; achado A9 da keel_libs, sonda `shapes_use`).

**Ferramenta**

- O alvo escrito como `typedef` de uma instância (`typedef buffer u8 text;`,
  `text t = buffer.of(src, 4);`) infere a instância, como o tipo direto; a
  instância continua a original (`keel_buffer_u8`), o alias só a nomeia. Antes,
  `from-without-target` (achado N2 da keel_libs). Sem mudança normativa.
- `-Wno-<nome>` e `-Werror` passam a valer para os diagnósticos do keel, como o
  manual (§7.7) e a spec da ferramenta (§7) já diziam (A2); função de módulo com
  dois modificadores só entra na instância do modificador que a assinatura cita
  (A1); binder `const T *p` do `walk` (A4, A5); `type T` não usado sem aviso do
  `cc` (A6); `dim` decimal de até 18 dígitos (A7); `implementation-limit` de
  instância com posição (A8).

## 0.4.1 (2026-11-25)

**Linguagem** (`keel-spec.md`)

- §4.2, `constexpr-name-missing`: um segundo token que não é palavra C no tipo
  de um `constexpr`, antes do nome, também é recusado — ele competia pela
  posição do nome sem que a gramática resolvesse qual dos dois era (achados
  2026-11-25, A2; antes, `constexpr i32 BIAS extra = 0;` tomava `extra` como
  nome em silêncio e só o `cc` recusava).

**Ferramenta**

- `--cgen-version` diz `cgen 0.4.1`.
- A1 (achados 2026-11-25): palavra de keel como nome de arquivo (`typedef i32
  pub;`), seguida de uma função cuja visibilidade usa a mesma palavra, gerava
  um C que lia além do fim da fonte, contido só por acaso pelo `LINE_CAP`; sem
  mudança normativa, só a emissão.
- A6, A3, A4b, A4 e A5 (achados 2026-11-25): protótipo multilinha deixa de ser
  recusado por `LINE_CAP` falso; os tempos quadráticos de splices numa linha
  lógica, de função longa e de muitas declarações caem (índice de nomes, laços
  por linha limitados, analisadores ociosos pulados); a tabela de instâncias
  não reserva mais 280 bytes por token. A arena padrão passou de 128 para
  256 MiB por invocação: com a reserva menor, o `implementation-limit` passa de
  cerca de 250 mil tokens para cerca de 900 mil (uns 3,5 MB de fonte); sem
  mudança normativa.
- S1 (achados 2026-11-25): `make -C tools/cgen asan` constrói um `cgen-asan`
  (ASan + UBSan, redzones entre as alocações da arena e índices checados nos
  buffers do bootstrap) e roda a suíte do cgen com ele; os testes aceitam
  `CGEN_BIN` para trocar o binário. Fora do pre-push (leva cerca de 7 min).

## 0.4.0 (2026-11-24)

**Linguagem** (`keel-spec.md`)

- §5.8, novo: `keel.bitbuffer(W) T` e `keel.bitslice(W) T`, sequência e vista
  de elementos de `W` bits, e `keel.bits`, o empacotamento que os dois
  compartilham. Diagnósticos novos: `bitbuffer-width-invalid` (erro, pelo
  compilador C) e `bit-value-out-of-width` (debug). A §5.8 "Biblioteca padrão"
  passou a §5.9.
- §4.2, regra 3 e `base-type`: as palavras C de um tipo aritmético (`unsigned char`, `long long`)
  são argumento de modificador e normalizam para o tipo keel. Diagnóstico novo: `c-type-spelling`
  (`warning`); `c-type-as-argument` fica para o que não tem tipo keel (`long`).
- §4.5, `..<` e `..=`: o limite superior de um intervalo leva um marcador; `a..<b` é `a..b`, e `a..=b` inclui `b`. Fim aberto (`a..`, `a..<`, `a..=`) é uma forma só. Vale em `x[...]`, `foreach` e no literal `range`. Debug novo: `inclusive-range-overflow`. Léxico e gramática (`dots`) ajustados.

**Backend** (`keel-c-backend.md`)

- §5.20, novo: a emissão de `bitbuffer` e `bitslice`; §5.17 ganha as três
  verificações dos verbos novos.
- §2.1: a tabela de nomes ganha as palavras C aritméticas e `struct S`; o C emitido usa o nome
  keel e a etiqueta renomeada.
- §5.17: `keel_inclusive(b)`, o limite exclusivo de `a..=b`, com `inclusive-range-overflow`; §5.2 regra 9, §5.3 regra 7 e §5.7 regra 2a dizem como cada construção o escreve.

**Rationale** (`keel-rationale.md`)

- Seção nova, "`bitbuffer` e `bitslice`": por que não há `ptr`, o layout por
  byte, o alinhamento de `partition`, `make` e `bytes`, e o módulo `keel.bits`.
- Nota nova em "Modificador e tipo modificado": por que `unsigned char` é aceito, normalizado, e por que `long` não.
- Seção nova, "Intervalos: o marcador do limite superior": por que `a..b` não é depreciado, o fim aberto, o `b + 1` e o `SIZE_MAX`.

**Base** (`base/keel/`)

- `bitbuffer.k`, `bitslice.k` e `bits.k`.
- `keel.k`: `keel_inclusive`, ao lado de `keel_index`.

**Ferramenta**

- A ligação (cgen-tool-spec §4.1, *desde 0.4.0*): os `.c` gerados passam a vir **antes** dos `.a`, `.so`, `-l`, `-L` e
  `-Wl,` da linha, seja qual for a ordem em que o usuário os escreveu. Antes, um
  `.a` ou um `-lfoo` dava `undefined reference` (o `.o` não dependia da ordem).
  O manual ganha o §7.6 (bibliotecas: fonte, C e exportar para C).
- Dois bugs do cgen (achados A1 e A3 de `keel_libs`, golden 083 e 084): o `.type.h`
  de uma instância inclui o `.type.h` do módulo de um argumento que é `typedef`
  de outro módulo e fica por valor num campo (`outcome item`); e um módulo
  genérico com mais de um modificador resolve o verbo sobre qualquer um deles,
  não só sobre o primeiro declarado.
- `typedef` de uma instância de modificador (achado A2 de `keel_libs`, golden 085):
  `typedef buffer u8 text;` e `typedef slice.slice const u8 view;` eram tratados
  como C opaco, embora `decl-typedef` aceite um `specifier` (spec §4.2). Agora o
  nome vale como a instância: o `typedef` sai com o símbolo canônico, a instância
  entra no fecho e os verbos do módulo aceitam o nome como contêiner, também em
  quem o importa.
- Tipos C como argumento de modificador (spec §4.2, regra 3 e `base-type`; backend §2.1;
  golden 086, achado de `keel_libs`): `slice const unsigned char`, `buffer long long`
  e `slice struct Person` são aceitos. As palavras C de um tipo aritmético são lidas
  como o tipo keel que designam (`u8`, `i64`, ...), em qualquer ordem, e o C emitido usa
  o nome keel. O uso emite o `warning` novo `c-type-spelling`, com o nome idiomático
  como dica. `c-type-as-argument` passa a valer só para o que não tem tipo keel (`long`,
  `unsigned long`, `long double`). O campo de um `struct` do módulo usa a etiqueta
  renomeada (`struct recs_Person`), e não a escrita.
- O `implementation-limit` diz o que estourou (E02, E03): o catálogo passa a `implementation limit: %s`, e cada
  ponto de emissão (binders, variáveis visíveis, delimitadores, tabelas de módulo, ilhas, fecho, raízes de busca)
  dá a própria frase, com o valor e o caminho. O que antes saía como `unexpected-token` ou "does not cover" por
  capacidade (`protocol` com mais de 16 itens, `array` com mais de 8 declaradores, `defer [now ...]` com mais de 8
  entradas, `parallel` com mais de 16 capturas) nomeia o limite; o de `match` com muitos rótulos não manda mais
  "encurtar a linha". Teste: `cli/limit_messages`.
- `..<` e `..=` (golden 087, `cli/range_marker`): o lexer junta o marcador às pontos (`..<`, `..=`, e `..<=` continua `..` e `<=`, com o diagnóstico `invalid-range-marker`); `isl_punct` e o emissor leem `..` como as pontos com ou sem marcador; `subscript.c`, `foreach.c`, `rangelit.c` e `parallel.c` (`0..=3` são quatro workers) tratam o `..=`; `base/keel.k` ganha `keel_inclusive`; `inverted-range-index` conta `a..=b` como `[a, b+1)`.
- `pub import`: `pub import M [as A] [types];` publica `A` como alias de quem o
  escreve (regra 7a do §4.1); o alcance segue qualquer cadeia de alias publicados, cada elo até onde foi publicado
  com `pub`, sem flatten de símbolos. `indirect-import` não dispara por esse alcance. Não há `priv import`.
  `import` e `pub import` procuram o caminho do nome completo do módulo a partir das raízes de fontes
  (cgen-tool-spec §4.6). Um pacote é uma pasta com um ou mais módulos de fachada.
- `keel.pool` e `keel.entity` (§5.9, golden 088): módulo novo da base, o desenho de índice geracional de
  `design/possibilidades.md` ("Handle: ponteiro com geração"), e não a versão com ponteiro sobre arena, descartada.
  `pool T` é `byref`, capacidade fixa, sem `realloc`; `entity {u32 index, u32 gen}`, 8 bytes, sem ponteiro.
  `alloc`/`free`/`reset` são verbos distintos; `free` é `consumes` sobre `e` (e não `invalidates`: o próprio valor
  fica inválido, não só o que dele deriva); `alloc` devolve `outcome entity`. `ptr` verifica a geração em debug
  (`entity-generation-mismatch`, como `buffer.ptr`); `at` verifica em toda build (como `buffer.at`). A geração é
  `u32` e satura em `UINT32_MAX` em release; em debug, a liberação que a levaria além disso é
  `pool-generation-overflow`. A geração da arena direta permite detectar a invalidação
  do pool em O(1).
- `--cgen-version` diz `cgen 0.4.0`; `test/run.sh AREA...` roda só uma fatia dos oráculos.
- Protótipos de verbos sem definição no módulo são tratados como rascunhos
  (spec §2.2, E03). O cgen emite `function-body-pending` na declaração e omite o
  rascunho do C. Na geração, uma referência ao rascunho produz
  `use-of-draft-function` no local do uso.
- Agregados nomeados com declaradores (golden 090, E03): a tag é definida no
  `.type.h`, a declaração `extern` dos objetos públicos vai para o `.h` e a
  definição dos objetos vai para o `.c`.
- A arena padrão do cgen passou de 64 para 128 MiB por invocação.
  `CGEN_ARENA_CAPACITY` continua configurável na compilação, e um estouro
  informa o tamanho efetivo e o consumo por categoria.
- Um conjunto `tags` passa de 16 a 128 constantes (o 17º item dava
  `unexpected-token`, apontando o início da declaração; achado 1 do xprk). Acima
  de 128, o diagnóstico novo `tags-limit-exceeded` diz o conjunto e o limite. É
  do cgen, não da linguagem: está só no `diag-messages.md`.
- O tamanho de uma declaração deixa de limitar a geração: uma tabela `pub array`
  com 30 ou mais referências a `tags` dava `a source line needs more than
  MAX_EDITS = 32 edits` (achado 2 do xprk). A causa estava no `.h`: o `extern`
  calculava as edições da declaração inteira para descartar as do inicializador.
  Agora só as de fora dos inicializadores são calculadas, e `MAX_EDITS` deriva
  de `LINE_CAP` (512), de modo que o limite de edições não vem antes do de linha.
  Caso 081 do golden. Resta o `LINE_CAP` (1024 bytes de C por linha física do
  fonte); o `implementation-limit` de capacidade passa a apontar a linha do `.k`
  (`arq.k:4: error: ...`) e a dizer como sair: quebrar a linha de origem. O limite está no `cgen-tool-spec.md` §7.1, na linha do `implementation-limit`.
- A recusa de uma instância pelo emissor (`implementation-limit`) passa a dizer
  em que construção e em que linha.
- `foreach` e `walk` sobre contêiner de módulo com `dim` (`bitbuffer(4) u8`,
  `m(4) u32`): o emissor lia o tipo pelo último `(` do detalhe da ilha e
  recusava. É o que faltava do A7 da `keel_coll`.
- Função de um módulo genérico que não cita parâmetro nem modificador (regra 20
  da §4.3): chamada qualificada de fora dava `from-without-target`, e de dentro
  de uma instância saía com o nome cru. Agora é chamada como a de um módulo
  comum.
- `static_assert` de topo num módulo genérico que cita um parâmetro: o emissor
  recusava (`implementation-limit`). Agora cada instância o leva no `.type.h`,
  com os valores substituídos.
- `x[a..b]` sobre modificador de módulo com `dim`: não era reconhecido e o `cc`
  recusava a expressão. O `range-index` usa uma dimensão (§4.5), e o acessor
  de posto completo, `x[i, j]`, continua à parte.
- `x[i, j]` sobre modificador de módulo com `dim` (spec §4.5, regra 1; backend
  §5.3.1): o cgen deixava a forma passar como veio (operador vírgula de C) e o
  `cc` recusava ou, pior, aceitava o que não devia. Agora sai
  `*ptr_N(x, (size_t[N]){i, j})`, com `&` quando o contêiner é valor, e um número
  de índices diferente de `N` dá `no-ptr-for-arity`. Caso 082 do golden, e
  `index-rank` em `test/cgen/diag/`. Não havia caso do golden que cobrisse a forma.
- `extent` com mais de 4 grupos `[k, n]` saía com código 0 e deixava o texto keel
  no `.type.h`, para o compilador C recusar (E03 dos achados). Agora é
  `extent-limit-exceeded` (do cgen, só no `diag-messages.md`), como o
  `tags-limit-exceeded`. Teste `test/cgen/cli/extent_limit.sh`.
- O teto de nome gerado passa de 255 a **215** caracteres (backend §2.4, regra 1
  e nova regra 5; D21; rationale "Por que o teto de nome é 215"). O símbolo de
  uma instância é também o nome dos seus arquivos, e o sistema de arquivos limita
  o componente a 255 antes dos sufixos. Medido na 0.4.0-dev, o teto de 255 era
  inalcançável: `write-failure` vinha desde 216 caracteres, `implementation-limit`
  desde 224, e `name-too-long` só aos 233 (E01 dos achados, opção A). Agora é um
  diagnóstico só, `name-too-long`, no 216º. O arquivo temporário da escrita tem
  nome curto e fixo (`.keel.<pid>.tmp`), e `NAME_CAP` sobe a 1024 para o caminho
  com a pasta não disparar antes. Testes `cli/name_limit.sh` e `cli/imports.py`.

## 0.3.0 (2026-11-19)

**Linguagem** (`keel-spec.md`)

- §4.3: o uso de um modificador de módulo com `dim` leva um valor para cada
  `dim`. Diagnóstico novo: `modifier-dimension-count` (erro). Antes, o uso sem
  as dimensões passava pelo cgen e falhava no compilador C
  (`unknown type name`).
- §4.1, regra 5: sem alias, o qualificador de um import é o nome do módulo por
  inteiro (`import m.t;` então `m.t.algo`). A regra não estava escrita; o cgen
  não resolvia nem essa forma nem a de um só segmento.
- §4.1, regra 6: `types` também injeta nu o nome de um conjunto de tags do
  módulo importado, não só tipos, modificadores e protocolos — o rationale já
  dizia isso (§4.1), mas a regra não estava na spec, e o cgen não injetava.

**Rationale** (`keel-rationale.md`)

- Seção nova, "O custo também é previsível: o laço que o compilador
  vetoriza": a previsibilidade do C gerado como justificativa de várias
  decisões, o que se mediu e o que keel recusa (`always_inline`).

**Documentação** (não normativa)

- `keel-manual.md` §3.11 e `keel-llm-context.md`: como escrever para o
  compilador C vetorizar e como conferir.

**Ferramenta** (`tools/cgen`)

- Correções dos achados da `keel_coll` sobre a 0.2.0 (`achados/README.md`): o
  ponteiro de função passado como argumento não recebe `&` (A6); a dimensão de
  `array` passada a `arena.from_array` pode ser expressão constante que começa
  por dígito (A5); `slice const T` com `T` struct sai grafado como C (A1); a
  instância de um genérico que devolve ou constrói instância de outro genérico
  pelos binders sai completa (A4).
- O `implementation-limit` de uma construção que o emissor não cobre passa a
  dizer `arquivo:linha:coluna` e a construção (A7, A9); a
  `cgen-tool-spec.md` §7.1 já pedia a posição.
- Achados do `xprk` (`achados/README.md`): `alias.Set.VALOR`, com `alias` de
  outro módulo, resolvia só até o tipo do conjunto e deixava `.VALOR` para o
  compilador C recusar (golden 075); um import sem alias não resolvia nenhuma
  forma do nome do módulo nos usos qualificados, nem o próprio por inteiro
  (regra 5); `types` não injetava o nome de um conjunto de tags (regra 6).

## 0.2.0

**Linguagem** (`keel-spec.md`)

- §4.12, regras 16 e 17: o corpo da função é conferido contra a própria
  assinatura. Diagnósticos novos: `role-missing` (erro) e `return-may-escape`
  (aviso). A regra 12 passa a remeter à regra 16.
- §4.14, regra 8: a função sobre protocolo é sempre `inline`. Escrever `inline`
  é permitido e redundante; não há forma fora de linha.
- §5.1, regra 10: o verbo de protocolo herda os papéis do protótipo. Com dois
  ou mais protocolos visíveis de mesmo nome e aridade, o verbo escreve ao menos
  a união dos papéis exigidos. Diagnóstico novo: `protocol-role-ambiguous`
  (erro).

**Backend** (`keel-c-backend.md`)

- §4.1: a invocação produz quatro arquivos por módulo (`.type.h`, `.h`, `.c` e
  `.keelsyms`), e não três. D28 acompanha.
- §2.4 e D22: `--pedantic-names` retirada; o teto de nome gerado é um só, 255.

**Ferramenta** (`cgen-tool-spec.md`)

- §4.11: tabela de símbolos `.keelsyms`, com a correspondência entre o nome
  manglado e o nome keel, para a depuração.
- §4.1: `--cgen-version` imprime, além de `cgen <versão>`, as linhas `commit`,
  `date` e `cc` (a procedência do binário).
- §4.1: `--pedantic-names` é reconhecida e recusada com `[implementation-limit]`.

**Cgen** (comportamento sem mudança de texto normativo)

- Correções vindas de duas análises externas: temporário de saída aberto com
  `O_EXCL`, mensagem de limite do emissor que nomeia o limite, erro de análise
  num `import` que já não cala o importador, e dimensões de módulo genérico no
  símbolo da instância do fecho.

## 0.1.2

Publicada em 2026-11-12. Só documentação e número da versão em relação à 0.1.1.
