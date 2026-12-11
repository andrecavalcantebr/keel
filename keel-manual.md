<!--
   FILE: keel-manual.md
   DESC: manual (not so quick start)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# keel — manual (not so quick start)

> **Versão descrita: keel 0.5.0** (`cgen 0.5.0`, tag `v0.5.0`). Se a sua versão
> for outra, desconfie dos detalhes: a spec e o `cgen --cgen-version` valem
> mais que este texto. `cgen --cgen-version` também imprime o commit de que o
> binário saiu, e é por ele que se distingue um build de desenvolvimento do
> lançamento.

Este não é um dos quatro documentos normativos (`keel-spec.md`,
`keel-rationale.md`, `keel-c-backend.md`, `cgen-tool-spec.md`): é um manual
para quem está aprendendo keel, derivado deles. Começa na ideia da linguagem,
passa pelas construções, pelos protocolos e pelos papéis, mostra como compilar
e o que sai, e termina na referência da API da base. Pode ficar defasado em
relação ao repositório; quando o manual e a spec divergirem, vale a spec.
Cada capítulo aponta o trecho dela que o sustenta.

**Como ler.** Os capítulos 1 a 7 formam um percurso, nessa ordem. O capítulo 8
é consulta. Os exemplos marcados *(verificado)* foram compilados com o `cgen`
0.1.1 ao escrever este texto (a 0.1.2 não mexe no código, só na documentação e no
número da versão); os trechos de C gerado são saída real, só
reformatada.

| # | Capítulo |
| --- | --- |
| 1 | [A ideia: ilhas num mar de C](#1-a-ideia-ilhas-num-mar-de-c) |
| 2 | [Primeiro programa: compilar e ver o que sai](#2-primeiro-programa-compilar-e-ver-o-que-sai) |
| 3 | [A linguagem em um passeio](#3-a-linguagem-em-um-passeio) |
| 4 | [Protocolos](#4-protocolos) |
| 5 | [Papéis: de onde vem o armazenamento](#5-papéis-de-onde-vem-o-armazenamento) |
| 6 | [Módulos genéricos, instâncias e `extent`](#6-módulos-genéricos-instâncias-e-extent) |
| 7 | [O `cgen` por dentro: opções, build e diagnósticos](#7-o-cgen-por-dentro-opções-build-e-diagnósticos) |
| 8 | [Referência da API da base](#8-referência-da-api-da-base) |

---

## 1. A ideia: ilhas num mar de C

Um arquivo `.k` é C. Dentro dele há **ilhas**: construções que keel reconhece
pela forma léxica (`module`, `defer`, `foreach`, `match`…) e pelos símbolos
que ela mesma registrou. O mar em volta é copiado byte a byte para o C
gerado.

Três consequências que valem desde o início:

- **keel não analisa as suas expressões C** nem resolve tipos de headers.
  Quem valida tipo é sempre o compilador C. Quando keel não consegue decidir
  algo, recusa em vez de adivinhar.
- **O dialeto de C é assunto seu.** `nullptr`, `typeof`, o que o seu compilador
  aceitar: keel não olha.
- **Macros não participam.** keel roda antes do pré-processador C; o que ela
  precisa reconhecer tem de estar escrito no fonte, não vir de expansão.

A regra que sustenta o resto: **toda construção tem uma tradução para C escrita
e legível**, e o custo dela está documentado. Você nunca precisa adivinhar o
que foi gerado; e este manual mostra o C de cada ideia importante.

> Referências: [README](README.md#por-que-existir) ·
> [spec cap. 1–2](keel-spec.md) ·
> [Rationale: fronteira com C](keel-rationale.md#fronteira-com-c-e-conflitos-léxicos).

---

## 2. Primeiro programa: compilar e ver o que sai

Crie `src/ola.k` *(verificado)*:

```keel
module ola;
import_c <stdio.h>;

pub int main(int argc, char **argv) {
    array char message[] = "Ola, keel!";
    puts(message);
    return 0;
}
```

- `module ola;` abre o módulo. O nome tem de concordar com o caminho do
  arquivo a partir da raiz (`src/net/http.k` declara `module net.http;`).
- `import_c <stdio.h>;` entrega o header ao compilador C. `puts` continua
  sendo C: keel não precisa conhecer a assinatura.
- `array char message[]` é um vetor C comum, marcado com `array` para que keel
  o registre (a dimensão e a verificação de índice dependem disso).
- `pub` exporta; sem `pub` nem `priv`, a declaração é `pub`.

### Compilar

O `cgen` é um driver no molde do `gcc`: transpila e chama o compilador C sobre
o que gerou. Trocar `gcc` por `cgen` numa linha de compilação é a forma
pretendida de uso.

```sh
cgen -I src src/ola.k -o ola    # transpila, compila e liga
./ola                           # Ola, keel!
```

`-I src` diz onde estão as raízes de módulos. Uma função de entrada pública
(`main` do módulo) basta: ao ligar, o `cgen` gera sozinho a unidade com o
`main` do C.

### O que ele escreveu

Por padrão a saída vai para `./gen` (`--dest-dir` muda):

```plain
gen/ola.c            ← o módulo traduzido
gen/ola.h            ← a interface pública (protótipos)
gen/ola.type.h       ← os tipos do módulo
gen/main_ola.c       ← o main do C, que chama ola_main
gen/keel.h           ← o prelúdio: i8…u64, f32, f64, KEEL_CHECK…
gen/keel.type.h
```

E o `ola.c` é isto (sem o cabeçalho e os `#include`):

```c
int ola_main(int argc, char **argv) {
    char message[] = "Ola, keel!";
    puts(message);
    return 0;
}
```

```c
/* main_ola.c */
int main(int argc, char **argv) { return ola_main(argc, argv); }
```

Duas regras de nome para guardar:

- **O símbolo C é o caminho do módulo + o nome**: `pub int main` do módulo
  `ola` é `ola_main`; do módulo `app.stats`, `app_stats_main`. Escrever `.k`
  nunca exige prever o nome final de nada: dentro de keel você escreve `main`.
- **O arquivo gerado leva o nome do símbolo do módulo**, não do caminho:
  `src/net/http.k` produz `gen/net/net_http.c` (e `.h`, `.type.h`).

Para só **ver o C**, sem chamar o compilador:

```sh
cgen --stop-after=gen -I src src/ola.k
```

> Referências: [spec §1–§4.1](keel-spec.md) ·
> [backend (nomes e artefatos)](keel-c-backend.md) ·
> [cgen-tool-spec](cgen-tool-spec.md). O capítulo 7 detalha a invocação.

---

## 3. A linguagem em um passeio

Cada subseção traz o essencial de uma construção e o C que ela gera. As
referências levam ao contrato completo.

### 3.1 Módulos, imports e visibilidade

```keel
module app.stats;
import keel.buffer as buffer types;   // traz o módulo; "types" injeta os nomes de tipo
import keel.slice  as slice;          // traz o módulo; nada é injetado
import_c <stdio.h>;                   // header C
```

- `import M as nome` dá um qualificador curto; chamadas escrevem
  `buffer.push(b, 1)`.
- `types` injeta sem qualificador os **nomes de tipo** do módulo: depois de
  `import keel.buffer as buffer types;` escreve-se `buffer i32 b;` em vez de
  `buffer.buffer i32 b;`.
- Dois módulos com `types` que injetem o mesmo nome (aqui, `cursor` de
  `buffer` e de `slice`) dão `duplicate-injected-name`. A saída é importar um
  deles sem `types` e escrever o tipo qualificado (`slice.slice i32 s`).
- A base inteira exige import explícito. O único implícito é o prelúdio `keel`
  (tipos primitivos e protocolos).
- `pub` e `priv` valem antes de declarações de arquivo. `priv` tira da
  interface (do `.h`) e não muda sozinho o *linkage* C.
- `extern_c { … }` insere declarações C no `.h` sem mudar seus nomes.
  Use `import_c` quando a biblioteca C já fornece um header.

Uma fachada pode publicar o alias de outro módulo. Em `matrix/matrix.k`,
`pub import matrix.linalg as linalg;` disponibiliza `m.linalg` a quem escreve
`import matrix.matrix as m;`. Pode haver vários elos, desde que cada alias
depois do import inicial seja publicado. A opção `types` só injeta nomes
no arquivo que escreve o import. Nos dois tipos de import, `matrix.linalg`
é procurado como `matrix/linalg.k` nas raízes de fontes, na ordem de busca.

`pub struct S { int x; } s0;` declara o tipo e a variável na mesma linha.
O cgen escreve a definição da tag no `.type.h`, uma declaração `extern`
no `.h` e a definição de `s0` no `.c`.

Durante o desenvolvimento, `pub i32 pending(void);` pode ficar como rascunho.
Se o módulo ainda não tem a definição correspondente, o cgen emite
`function-body-pending` e preserva a assinatura para análise. O C gerado
omite o rascunho. Um uso que precise chegar ao C dá
`use-of-draft-function` no ponto do uso. Se há uma definição de mesmo nome
e aridade no mesmo módulo, o protótipo é uma declaração adiantada e não avisa.

Os tipos primitivos são `i8…i64`, `u8…u64`, `f16`, `f32`, `f64`, `bf16`, com
largura e representação fixas (não são aliases de `int`). `bool`, `char`,
`size_t` e `ptrdiff_t` conservam o contrato do C.

### 3.2 `array`: vetor C com dimensão registrada

```keel
array i16 dados[3] = {1, 2, 3};
dados[1] = 20;                 // índice verificado contra 3 (ver --checks)
```

`array` não é um tipo novo: é o marcador que faz keel registrar a dimensão. Em
`foreach` e em `x[a..b]` isso é o que permite ao tradutor saber o comprimento.

### 3.3 Modificadores: `buffer`, `slice`, `outcome`, `tagged`

Um **modificador** atua sobre o tipo que o segue e define representação e
operações:

```keel
buffer i32 data;          // sequência que cresce até a capacidade, com dono
slice  const char text;   // vista de extensão fixa; não possui nada
outcome i32 r;            // um i32 mais um código de resultado
tagged Cycle void state;  // uma etiqueta de um conjunto declarado
```

`buffer T` e `slice T` são o par memória/visão: um possui o armazenamento e
pode crescer; o outro descreve um trecho e não possui nada. Um modificador
`byref` (como `buffer`) é sempre passado por ponteiro; os demais passam por
valor.

**Tipos C como argumento (migração) *(desde 0.4.0)*.** O idioma é escrever o tipo
keel, `slice const u8`. Código C que já existe escreve `unsigned char`, e o
`cgen` aceita: lê como `u8`, gera a mesma instância e avisa com a grafia
idiomática.

```keel
typedef slice const unsigned char bytes;     // aceito
```

```text
a.k:1:9: warning: `unsigned char` as a modifier argument is the keel type `u8`: write `u8`, ... [c-type-spelling]
```

| C | keel |
| --- | --- |
| `signed char`, `unsigned char` | `i8`, `u8` |
| `short`, `unsigned short` | `i16`, `u16` |
| `int`, `signed`, `unsigned` | `i32`, `u32` |
| `long long`, `unsigned long long` | `i64`, `u64` |
| `float`, `double` | `f32`, `f64` |

A ordem das palavras e o `int` opcional não importam (`long long unsigned int` é
`u64`). `char` e `bool` ficam como são. `long` não tem tipo keel, porque a largura
muda com o alvo: escreva `i32` ou `i64` (`c-type-as-argument`). `struct Person`,
`union` e `enum` valem como argumento, e o C emitido usa a etiqueta do módulo. A
tabela vale só para argumento de modificador; `unsigned char x;` solto continua
sendo C. `-Wno-c-type-spelling` cala o aviso durante a migração.

### 3.4 `defer`: limpeza que acompanha o escopo

```keel
pub int first(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) return EOF;
    defer fclose(file);       // corre em todas as saídas, em ordem reversa
    return fgetc(file);
}
```

```c
int reading_first(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) return EOF;

    { int keel__rv0 = fgetc(file);
    fclose(file);
    return keel__rv0; }
}
```

Não há runtime: o tradutor varre os pontos de saída e injeta o corpo em cada
um. A expressão do `return` é avaliada **antes** da limpeza (por isso o
temporário `keel__rv0`).

### 3.5 Travessia: `foreach`, `walk` e intervalos

```keel
range indices = 0..2;                       // meio-aberto: 0 e 1
foreach (size_t i : indices) { /* … */ }    // um binder: Countable
foreach (i32 x, size_t i : xs) { /* … */ }  // valor + índice: length + get
foreach (i32 *p, size_t i : xs) { *p += 1; }// ponteiro + índice: length + ptr
walk (i32 *p, buffer.cursor c : xs) { /* … */ }  // cursor: begin/has_next/next
```

`foreach` conta de `0` a `length`; `walk` usa um cursor e não pede
comprimento. O C de um `foreach` sobre um `slice` *(verificado)*:

```c
{ keel_slice_i32 keel__c0 = s;
  size_t keel__n0 = keel_slice_i32_length(keel__c0);
  for (size_t i = 0; i < keel__n0; i++) {
      i32 x = keel_slice_i32_get(keel__c0, i);
      total += x; } }
```

Qual contêiner serve em cada forma é assunto do capítulo 4: **protocolos**.
Fatiar usa a mesma ideia: `b[0..3]` chama `as_slice`, e `x[a..]`, `x[..b]` e
`x[..]` completam a forma.

**Intervalo inclusivo *(desde 0.4.0)*.** `a..b` é meio-aberto, `[a, b)`; `a..<b`
diz o mesmo com o marcador, e `a..=b` inclui o limite:

```keel
foreach (size_t i : 1..=3) { /* 1, 2 e 3 */ }
range r = 2..=4;                    // [2, 5)
slice i32 t = s[1..=3];             // os elementos 1, 2 e 3
slice i32 u = s[4..=];              // de 4 até o último (igual a s[4..] e s[4..<])
```

O C que sai usa `keel_inclusive(b)`, que é `b + 1`; se `b` for `SIZE_MAX` o
programa em debug aborta com `inclusive-range-overflow`, e em release o
intervalo vai até o fim do contêiner. Sem limite superior os três marcadores
são a mesma coisa. `a..<=b` não é uma forma: o cgen recusa com `invalid-range-marker`.

### 3.6 Resultado: `outcome` e a cauda `else`

`outcome T` é um resultado **final**, de dois estados, com um valor associado.
A extração é sempre explícita:

```keel
pub outcome i16 accept(i16 entry) {
    outcome i16 r = {0};
    if (entry < 0) return outcome.fail(r, entry);
    return outcome.win(r, entry);
}

pub i16 get_value(i16 entry) {
    outcome i16 res = accept(entry) else 0;   // falhou? vira sucesso com valor 0
    return outcome.value(res);
}
```

A cauda `else` trata a falha no ponto da declaração: `else <valor>` usa o
valor padrão (exige `Winnable`), e `else return -1;` age sobre a falha (exige
`Failable`). Nunca há conversão automática de `outcome i16`
para `i16`.

### 3.7 Tags e `match` *(verificado)*

```keel
module cycle;
import keel.tagged as tagged types;

pub tags Cycle [WAIT, END];          // conjunto fechado; constantes em caixa alta

pub int run(void) {
    tagged Cycle void state = {0};   // valor etiquetado por Cycle, sem valor associado
    tagged.mark(state, WAIT);        // estado inicial
    int steps = 0;
    bool finished = false;

    while (!finished) {              // o laço é do programa; match não laça
        match (state) {              // exaustividade verificada
            WAIT:
                steps++;
                if (steps == 3) tagged.mark(state, END);
            END:
                finished = true;
        }
    }
    return steps;                    // 3
}
```

`tagged Cycle void` é um valor etiquetado por `Cycle`; com `void` no lugar do
tipo do valor, só a etiqueta existe. `tagged.mark` escreve a etiqueta, e
`match` despacha sobre ela (`tagged` atende `Taggable`, §4). Uma mudança de
etiqueta só é vista no próximo despacho do laço.

O `match` gera um `switch` que só escolhe um rótulo; os corpos dos braços ficam
fora dele, para preservar `break` e `continue` do usuário. Não há passagem
automática de um braço ao seguinte, e um valor fora do conjunto é um erro de
execução (`tag-out-of-range`), ligado por padrão.

### 3.8 Estado cooperativo: `corot`

`corot` é o estado de uma função que se chama em ciclos, com três estados:
andamento, sucesso, falha. O valor que ela produz viaja pelo contexto (um
parâmetro), não pelo retorno:

```keel
priv corot count(i16 *counter, i16 limit) {
    corot r = {0};
    ++*counter;
    if (*counter < limit) return corot.again(r);   // ONGOING
    return corot.win(r);                            // SUCCESS
}
```

`keel.routine` compõe participantes assim (`routine.seq`, `routine.par`, §8).
`outcome` e `corot` **não** são intercambiáveis: um é resultado final, o outro,
progresso.

### 3.9 `parallel`: execução particionada

```keel
parallel sum ALL (size_t w : 0..4; slice.slice i32 part : xs; (totals)) {
    u32 t = 0;
    walk (i32 *p, slice.cursor c : part) { t += (u32)*p; }
    totals[w] = t;
}
if (parallel.ok(sum)) { /* … */ }
```

O bloco chama `partition` do contêiner uma vez por worker (quem divide é o
**verbo**, não uma fórmula embutida) e declara um símbolo de controle (`sum`)
que se consulta depois. Percorrer a parte é escolha do corpo. A **política**
diz o que conta como sucesso: `ALL` exige que nenhum worker falhe; `ANY` pede
uma vitória; um número `N` (constante conhecida, `N >= 1`) pede `N` vitórias.
Só `win;` conta a favor e só `fail;` conta contra; o fim natural do corpo não
é nenhum dos dois. Sob `ANY` ou `N`, atingir o alvo de vitórias **sinaliza
interrupção** aos demais workers, que a consultam com
`parallel.interrupted(nome)` e decidem se param (`fail;` não sinaliza). O
bloco sempre aguarda todos os workers. Captura escalar é
**cópia por worker**: escrever nela é `captured-write`; a saída vai num
contêiner indexado por posição disjunta (`totals[w]`).

O mecanismo (série ou OpenMP) é escolha da invocação (`--parallel-lowering`)
e não muda a semântica.

### 3.10 Um programa de ponta a ponta *(verificado)*

Arena, buffer, fatia e travessia juntos, em `src/app/stats.k`:

```keel
module app.stats;
import keel.arena  as arena  types;
import keel.buffer as buffer types;
import keel.slice  as slice;
import keel.array  as array;

pub int main(int argc, char **argv) {
    array u8 storage[256];
    arena a = {0};
    arena.from_array(a, storage);          // a região vive no vetor local

    i32 *raw = arena.alloc(a, i32, 4);     // 4 × i32 dentro da arena
    buffer i32 b = buffer.from(raw, 4);    // buffer vazio sobre esse espaço
    buffer.push(b, 10);
    buffer.push(b, 20);
    buffer.push(b, 12);

    slice.slice i32 s = b[0..3];           // vista dos 3 primeiros
    i32 total = 0;
    foreach (i32 x, size_t i : s) total += x;
    return total == 42 ? 0 : 1;
}
```

```sh
cgen -I src src/app/stats.k -o stats && ./stats; echo $?    # 0
```

O C gerado para o miolo:

```c
keel_arena a = {0};
keel_arena_from_array(&a, storage, 256);

i32 *raw = (i32 *)keel_arena_alloc2(&a, sizeof(i32), _Alignof(i32), 4);
keel_buffer_i32 b = keel_buffer_i32_from(raw, 4);
keel_buffer_i32_push1(&b, 10);
/* … */
keel_slice_i32 s = keel_buffer_i32_as_slice2(&b, 0, 3);
```

Repare em dois fatos: `buffer` é `byref`, então vai por ponteiro (`&b`); e
`arena.alloc(a, i32, 4)` virou `sizeof`/`_Alignof` na chamada: o tipo escrito
vira dois números e a função de arena é uma só para todos os tipos (§6).

### 3.11 O custo é o do C: escrever para o compilador vetorizar

keel não põe camada nenhuma entre o seu laço e o compilador C. O C gerado é o
corpo do `.k` copiado; as funções da base são `static inline`; `foreach`,
`walk` e a indexação viram `for` e `while` sobre ponteiro e índice. Por isso o
que acelera um programa keel é o que acelera C. Em laço de dados, o que mais
conta é o compilador **vetorizar** o laço (processar vários elementos por
instrução). Esta seção diz o que keel garante, o que deixa para você e como
conferir. Os números são de uma máquina (Ryzen 7 5825U, gcc 13.3,
`-O3 -march=native`): valem como ordem de grandeza, não como promessa.

**O que keel garante** *(verificado: `cgen` 0.3.0 e gcc 13.3 com
`-fopt-info-vec-optimized`)*. As formas abaixo geram laços que o gcc vetoriza,
e obter uma vista (`slice`, `partition`) é por valor e O(1):

```keel
pub i32 sum_index(slice i32 s) {                     // indexação s[i]
    i32 t = 0; size_t n = slice.length(s);
    for (size_t i = 0; i < n; ++i) t += s[i];
    return t;
}
pub i32 sum_foreach(slice i32 s) {                   // foreach: ponteiro + índice
    i32 t = 0;
    foreach (i32 *p, size_t i : s) { (void)i; t += *p; }
    return t;
}
pub u32 count_lt(slice u32 s, u32 x) {               // walk: cursor
    u32 c = 0;
    walk (u32 *p, slice.cursor cu : s) c += (*p < x);
    return c;
}
```

Também vetorizam o laço C sobre `slice.ptr(s)` e `foreach (size_t i : 0..n)`.
Nenhuma forma de travessia custa mais do que o laço que você escreveria à mão.

**O que fica para você.** O compilador só vetoriza o que é uma redução simples
sobre dados contíguos. Três regras decidem a maior parte dos casos:

1. **Redução vetoriza; saída antecipada não.** Contar acertos vetoriza. Achar
   o primeiro acerto e sair do laço, não. Para buscar em dado grande, varra em
   blocos: um OR sem desvio dentro do bloco (vetoriza) e só então procure o
   acerto dentro do bloco que bateu.

```keel
pub u32 count_eq(slice u32 s, u32 x) {               // vetoriza
    u32 c = 0;
    foreach (u32 *p, size_t i : s) { (void)i; c += (*p == x); }
    return c;
}
pub size_t first_eq(slice u32 s, u32 x) {            // NÃO vetoriza: sai no primeiro acerto
    size_t n = slice.length(s);
    for (size_t i = 0; i < n; ++i) if (s[i] == x) return i;
    return SIZE_MAX;
}
pub size_t first_eq_blocked(slice u32 s, u32 x) {    // o OR do bloco vetoriza
    size_t n = slice.length(s), i = 0;
    u32 *p = slice.ptr(s);
    for (; i + 32 <= n; i += 32) {
        u32 hit = 0;
        for (size_t j = 0; j < 32; ++j) hit |= (p[i + j] == x);
        if (hit) for (size_t j = 0; j < 32; ++j) if (p[i + j] == x) return i + j;
    }
    for (; i < n; ++i) if (p[i] == x) return i;
    return SIZE_MAX;
}
```

   O gcc relata `loop vectorized` em `count_eq` e no laço interno de
   `first_eq_blocked`, e em mais nenhum. Numa busca em 4096 `u32`, a forma em
   blocos ficou em torno de 135 ns, contra algo perto de 900 ns do laço com
   saída antecipada.

2. **Compare direto, não por ponteiro de função.** Num módulo genérico, `==` e
   `<` sobre `T` escalar entram no corpo e o compilador os vê. Um comparador
   guardado como ponteiro de função na estrutura (`s->eq(&a, &b)`) custa uma
   chamada indireta por elemento e impede a vetorização: na mesma busca de 4096
   `u32`, foi de ~900 ns (chamada direta) a ~5000 ns (ponteiro guardado na
   estrutura). `memcmp` também fica como chamada e quebra o laço; para igualdade
   bit a bit de um `T` qualquer, compare por palavras, com `memcpy` de tamanho
   constante, que o compilador transforma em uma carga:

```keel
if (sizeof(T) == 4) { u32 x, y; memcpy(&x, a, 4); memcpy(&y, b, 4); return x == y; }
if (sizeof(T) == 8) { u64 x, y; memcpy(&x, a, 8); memcpy(&y, b, 8); return x == y; }
```

3. **Struct: guarde a chave numa coluna.** Para buscar por chave num conjunto
   de structs, não varra as structs: guarde a chave em uma coluna escalar
   (`extent`, §6.2) e o resto dos campos em outras. O laço de busca passa a
   varrer só a coluna da chave, contígua e escalar, que é o caso da regra 1.

**Como conferir.** Compile com otimização e peça ao gcc o relatório:

```sh
cgen -I src --dest-dir gen -c src/busca.k -o busca.o -std=c2x -O3 -march=native \
     -fopt-info-vec-optimized -fno-ipa-icf
```

`-fno-ipa-icf` evita uma armadilha: o gcc funde funções idênticas e relata a
vetorização só de uma delas, o que faz outra parecer não vetorizada.

**Por que keel é assim.** O custo está à vista: o C gerado é legível e é o que
roda. keel não promete que o compilador vai inlinar um comparador guardado em
ponteiro nem emite atributos que dependam da heurística de um compilador
(`always_inline`): um alvo embarcado, compilado com outro compilador (RISC-V
com LLVM, por exemplo), não pode contar com isso. Você escolhe a forma do laço;
keel garante que a forma que você escolheu chega ao compilador como está. Um
comparador conhecido na geração, como parâmetro de instanciação, é um caminho
futuro (`ROADMAP.md`), não parte da linguagem hoje.

---

## 4. Protocolos

Esta é a ideia que mais distingue keel de um gerador de código com tipos
privilegiados. Uma construção do núcleo não conhece uma lista de tipos
abençoados: **procura verbos, por nome e aridade**. Declare os verbos e o seu
tipo participa.

keel não tem `implements`. Um tipo atende um protocolo quando o módulo que o
declara tem os verbos certos: **conformidade estrutural**, verificada no uso.
Não há registro a fazer, marcação a escrever nem permissão a pedir, e keel não
distingue um módulo da base de um módulo seu ao resolver.

### 4.1 Os protocolos da base

Moram no prelúdio `keel`, visíveis sem import:

| Protocolo | Exige | Usado por |
| --- | --- | --- |
| `Countable` | `first`, `limit` | `foreach` de um binder |
| `IndexPtr` | `length`, `ptr` (produto `child`) | `x[i]`; `foreach` de dois binders, binder por ponteiro |
| `IndexGet` | `length`, `get` | `foreach` de dois binders, binder por valor |
| `Sliceable` | `length`, `as_slice` | `x[a..b]`; `slice.of` |
| `Traversable` | `begin`, `has_next`, `next` | `walk` |
| `Partitionable` | `partition` | `parallel` |
| `Taggable` | `tag` | `match` sobre valor marcado |
| `Failable` | `failed` | `else` sem valor |
| `Winnable` | `win` (com default) | `else` com valor |

### 4.2 Fazendo o seu tipo entrar em `walk` *(verificado: golden 019)*

Uma lista encadeada comum não tem `length` nem `ptr`, e é percorrível do mesmo
jeito: `walk` só pede `begin`, `has_next` e `next`.

```keel
module lst;

pub typedef struct Node { i32 v; struct Node *link; } Node;
pub typedef struct { Node *head; } List;
pub typedef struct { Node *current; } cursor;

pub inline cursor begin(List *l)               { cursor c = { l->head }; return c; }
pub inline bool   has_next(List *l, cursor *c) { return c->current != NULL; }
pub inline i32   *next(List *l, cursor *c) {
    i32 *p = &c->current->v;
    c->current = c->current->link;
    return p;
}

pub i32 sum(List *l) {
    i32 t = 0;
    walk (i32 *p, lst.cursor c : l) { t += *p; }
    return t;
}
```

Nenhum desses verbos vem da base; o protocolo é resolvido pelos símbolos do
módulo. Como não há sobrecarga por tipo C, **um módulo dá um só `begin`** a um
receptor: o verbo pertence ao módulo.

### 4.3 Declarando um protocolo próprio

```keel
pub protocol Countable type C {
    type index;                 // tipo associado
    index first(C *x);
    index limit(C *x);
}

protocol Both [IndexGet, Sliceable];   // composição: a união dos verbos
```

Dentro das chaves, `type nome;` declara um tipo associado e cada
`retorno verbo(parâmetros);` é um verbo exigido, sem corpo. Um protocolo **não
emite C**. Composição significa conjunção.

### 4.4 Funções sobre protocolo

Um parâmetro cujo tipo é um protocolo torna a função genérica sobre ele, como
uma interface de Java, mas resolvida na tradução, sem vtable nem objeto:

```keel
pub inline i32 span(Countable items) { return limit(items) - first(items); }

void inspect(Traversable C items) {
    walk (C.elem *v, C.cursor c : items) { use(*v); }
}
```

- Cada combinação de tipos concretos usada numa chamada gera **uma instância**
  da função, com o tipo concreto na assinatura C (por ponteiro se for
  `byref`).
- O corpo só pode chamar sobre o parâmetro os verbos do protocolo, mesmo que o
  tipo concreto tenha outros.
- `C.nome` (com o identificador entre o protocolo e o parâmetro) é o tipo
  associado ligado ao tipo concreto.
- Um tipo que não atende é `protocol-not-satisfied`.

*Estado do cgen 0.1.2.* O caso coberto pelo golden é uma função
`pub inline` sobre um tipo comum do próprio módulo (caso 065). Nos meus testes,
uma função `pub inline` do programa chamada com um `buffer` ou `slice` da base
não gerou o corpo da instância, e a ligação falhou com símbolo indefinido.
Enquanto isso não estiver coberto, para tipos da base prefira os verbos
diretos (`buffer.push`, `slice.length`…) ou o `foreach` no próprio ponto de
uso. Relato à parte, ainda sem cartão.

> Referências: [spec §4.4, §4.14, §5.1](keel-spec.md#51-protocolos) ·
> [Rationale: contrato nomeado](keel-rationale.md#contrato-nomeado-conformidade-estrutural).

---

## 5. Papéis: de onde vem o armazenamento

Papéis são quatro palavras na assinatura de uma função: `parent`, `child`,
`invalidates` e `consumes`. Dizem ao tradutor **de onde vem o armazenamento** de
um valor e **quais operações o invalidam**. Com isso o `cgen` pega, na
tradução, dois erros clássicos: usar um valor depois que o dono dele foi
resetado, e devolver algo que aponta para a pilha da própria função.

Não geram campos, parâmetros nem código: a chamada sai como uma chamada C
comum. São contextuais e só valem antes do tipo de um parâmetro (`child`
também antes do tipo de retorno); fora disso, `role-position`.

### 5.1 Os quatro papéis

| Papel | Significado |
| --- | --- |
| `parent` | O argumento é a **origem** do armazenamento. |
| `child` | O argumento ou retorno é um **produto** que depende dos `parent` da chamada. |
| `invalidates` | A chamada invalida os produtos do argumento; o argumento continua válido. |
| `consumes` | A chamada invalida o argumento, seus produtos e seus descendentes. |

As assinaturas da arena, na base:

```keel
pub bool from_array(child invalidates arena *a, parent array u8 storage[size_t n]);
pub child T *alloc(parent arena *a, type T, size_t count);
pub void reset(invalidates arena *a);
pub void restore(invalidates arena *a, size_t mark);
```

Uma posição pode ter um papel de cada eixo, em qualquer ordem *(desde 0.6.0)*:
`child invalidates arena *a` diz que `a` é refeito pela chamada (produto dos
`parent`) e que o que já tinha saído dele deixa de valer. Dois do mesmo eixo
(`child parent`) são `role-position`.

Uma função sobre protocolo (§4.14 da spec) também escreve papéis, no parâmetro
de protocolo e no retorno, e eles valem no ponto de chamada *(desde 0.6.0)*:
`slice.of` é `child C.view of(parent Sliceable C x)`. Ela não herda os papéis
dos verbos que o corpo chama.

`invalidates` e `consumes` são dois papéis porque descartam coisas
diferentes: resetar uma arena descarta os produtos, mas o descritor segue em
uso; liberar uma entidade torna inválida também a própria entidade. A
distinção é **declarada**, nunca deduzida do nome `reset` ou `free`.

### 5.2 Como a análise raciocina

Cada símbolo conhecido guarda o conjunto dos símbolos de que depende e dois
estados: *origem local* e *inválido*.

1. Uma chamada torna cada produto `child` dependente de todos os argumentos
   `parent`. O produto é o argumento na posição `child`, ou o símbolo que
   recebe o retorno `child` numa declaração ou atribuição simples.
2. Um `array` automático é *origem local*. Dependência e origem local se
   propagam transitivamente.
3. `invalidates` invalida os produtos do argumento e seus descendentes;
   `consumes` invalida também o argumento.
4. Usar um símbolo inválido é `child-region-after-invalidation`; retornar um
   símbolo cuja procedência inclui origem local da função é `region-escape`.
5. Uma chamada escrita como argumento `parent` vale como um temporário que só
   existe na análise *(desde 0.6.0)*: `matrix.borrow(slice.of(a))` depende de
   `a` como se fosse escrito em dois passos. Uma cópia direta
   (`b = a;`, `T b = a;`) faz de `b` filho de `a` *(desde 0.6.0)*: ele herda o que `a`
   depende e é invalidado com ele. Se `a` for reatribuído depois, `b` continua preso
   à origem antiga. Campos, elementos de contêiner, `(a)` e cópias dentro de funções
   sem papéis continuam fora.

O papel pertence à **posição** na assinatura, não ao símbolo: o mesmo símbolo
pode ser produto de uma chamada e origem de outra.

**O corpo é conferido contra a própria assinatura** em dois casos *(desde 0.2.0)*;
um `return expr;` vale como `T t = expr; return t;`. Faltando o papel, é
`role-missing`:

- o retorno depende de um parâmetro: o parâmetro precisa de `parent` e o
  retorno de `child`;
- uma chamada do corpo invalida ou consome um parâmetro: o parâmetro precisa de
  `invalidates` ou `consumes` (`consumes` basta onde se exige `invalidates`).

Num `return` cuja expressão não é um símbolo nem uma chamada reconhecida, cada
símbolo operando que depende de armazenamento local ou de parâmetro sem papel é
`return-may-escape`, só um aviso.

Consequência prática: quem embrulha um verbo com papéis precisa repetir os
papéis. `slice.of(s)` devolvido de um parâmetro exige `parent` em `s` e `child`
no retorno; refazer uma arena recebida (`arena.from_array(a, ...)`) exige
`invalidates` em `a`.

### 5.3 Os dois erros, de verdade *(verificado)*

```keel
module app.bad;
import keel.arena as arena types;
import keel.array as array;

pub int use_after_reset(void) {
    array u8 storage[64];
    arena a = {0};
    arena.from_array(a, storage);       // a depende de storage (local)
    i32 *p = arena.alloc(a, i32, 4);    // p depende de a
    arena.reset(a);                     // p inválido; a continua válido
    return *p;                          // ← erro
}

pub i32 *escape(void) {
    array u8 storage[64];
    arena a = {0};
    arena.from_array(a, storage);
    i32 *p = arena.alloc(a, i32, 4);
    return p;                           // ← erro
}
```

```plain
src/app/bad.k:11:13: error: `p` is used after `reset` invalidated the storage it comes from [child-region-after-invalidation]
src/app/bad.k:19:12: error: `p` is returned, and its storage comes from an `array` local to the function: it ends with the function [region-escape]
```

Os mesmos erros aparecem por cópia direta, por chamada aninhada e pela falta de
papel num invólucro *(desde 0.6.0 para os dois primeiros)*:

```keel
module app.more;
import keel.arena as arena types;
import keel.array as array;
import keel.slice as slice;

priv child i32 *grab(parent arena *a) { return arena.alloc(a, i32, 4); }
priv child slice.slice i32 view(parent slice.slice i32 s) { return s; }

pub int alias_after_reset(void) {
    array u8 storage[64];
    arena a = {0};
    arena.from_array(a, storage);
    i32 *p = grab(a);
    i32 *q = p;                         // q é filho de p
    arena.reset(a);
    return *q;                          // ← erro
}

pub slice.slice i32 nested(void) {
    array i32 local[6] = {0};
    return view(slice.of(local));       // ← erro: a chamada interna vale como temporário
}

pub slice.slice i32 forgot(slice.slice i32 s) {
    return slice.of(s);                 // ← erro: faltam `parent` em s e `child` no retorno
}
```

```plain
src/app/more.k:16:13: error: `q` is used after `reset` invalidated the storage it comes from [child-region-after-invalidation]
src/app/more.k:21:12: error: `view` is returned, and its storage comes from an `array` local to the function: it ends with the function [region-escape]
src/app/more.k:25:12: error: the body returns something that comes from `s`: the signature needs `parent` on `s` [role-missing]
src/app/more.k:25:12: error: the body returns something that comes from `s`: the signature needs `child` on the result [role-missing]
```

### 5.4 Papéis nas construções

As construções valem como a chamada do verbo correspondente, com o contêiner
na posição `parent`:

- `x[a..b]` chama `as_slice`; o `slice` resultante depende de `x`.
- `foreach` de binder **por ponteiro** chama `ptr`; o binder por valor é cópia
  e não gera dependência.
- `walk` usa `begin` e `next`; `parallel`, `partition`.

Por isso uma fatia de um `buffer` clonado numa arena fica inválida quando a
arena reseta, sem que você escreva um papel sequer: os verbos da base já os
declaram (tabela em §8.3).

### 5.5 Papéis e protocolos

Um papel escrito no protótipo de um protocolo é parte do contrato. O
implementador que não escreve papéis **herda** os do protótipo:

```keel
pub cursor begin(List *l);            // herdado: parent l, child retorno
pub i32   *next(List *l, cursor *c);  // herdado: parent l, child retorno
```

Escrever papéis diferentes dos do contrato é `protocol-role-mismatch`.

### 5.6 O que a análise não promete

- É **lexical**: não segue o fluxo do C, chamadas opacas, campos, elementos de
  contêiner nem ponteiros crus. A cópia direta de um símbolo (`f = e;`) é
  seguida, mas `f = (e);`, `f = s.campo;` ou uma cópia feita dentro de uma
  função sem papéis não são. Ausência de diagnóstico não prova validade.
- Atribuição de uma expressão sem papel descarta as dependências: o símbolo
  fica *sem garantia*, o que é diferente de *válido*. Reatribuir `e` depois de
  `f = e;` não solta `f` da origem antiga de `e`.
- O resultado da chamada não conta: a relação vale mesmo se a operação falhar.
- keel só confere o corpo nos dois casos da §5.2 (retorno que depende de
  parâmetro, e chamada que invalida parâmetro). Que o corpo cumpra o resto do
  que o papel promete é responsabilidade do programa.
- Formas cruas (`slice.from(T, p, n)`, `buffer.from(p, cap)`) não têm
  `parent`: a procedência é afirmada pelo programa.

> Referências: [spec §4.12](keel-spec.md) ·
> [Rationale: papéis e núcleo mínimo](keel-rationale.md#papéis-e-núcleo-mínimo).

---

## 6. Módulos genéricos, instâncias e `extent`

### 6.1 Módulos genéricos e instâncias

Um módulo pode ter parâmetros na linha `module`: `type T`, `dim N`, `tags E`.
Cada combinação de argumentos usada vira uma **instância**, com os próprios
arquivos e símbolos. É assim que a base é escrita (`keel.buffer type T`).

```keel
module coll type T;

pub constexpr i32 EMPTY = -1;            // não cita T nem stack: emitida UMA vez

pub modifier stack byref { size_t cap, len; T *ptr; }

pub inline size_t length(stack *s) { return s->len; }   // da instância; sai inteira no header

pub bool push(stack *s, T v) {           // pub sem inline: o corpo precisa de dono
    if (s->len == s->cap) return false;
    s->ptr[s->len++] = v;
    return true;
}
```

```keel
module instances;
import coll;
instance coll.stack i32;     // o corpo de push mora AQUI
```

Uso: `stack i32 s; push(s, 7);` com `import coll types;`. O C gerado nomeia a
instância `coll_stack_i32` (`coll_stack_i32.type.h`, `.h`) e `EMPTY` fica
`coll_EMPTY`, sem o argumento.

Três regras que mordem:

- **`instance` decide onde o corpo mora; não gera a instância.** A geração
  segue o **uso**. Sem uma linha `instance` em algum módulo do programa, uma
  função `pub` sem `inline` de um genérico não tem corpo e a ligação falha.
- **Um módulo genérico não compila sozinho** (`generic-source-without-instance`).
  Entra no build por uso ou por `--instance`:

  ```sh
  cgen -c --instance "coll.stack i32" -o coll_stack_i32.o
  ```
- **`type T` de uma função tem duas naturezas, decididas pela declaração.**
  *Seleção*, quando `T` é o `type` da linha `module`: o tipo escrito na
  chamada escolhe a instância (`slice.from(f32, p, n)` →
  `keel_slice_f32_from(p, n)`). *Apagado*, quando `T` não é parâmetro do
  módulo: vira dois `size_t` (tamanho e alinhamento) e a função é uma só no C
  (`arena.alloc(a, i32, n)` → `keel_arena_alloc2(a, sizeof(i32), _Alignof(i32), n)`).

Dentro de um módulo genérico, `T` é opaco: um valor de tipo `T` não participa
de `foreach`, `walk`, `match` nem indexação.

> Referências: [spec §4.3, §4.4](keel-spec.md) ·
> [backend §5.19](keel-c-backend.md).

### 6.2 `extent`: colunas com extensão verificada *(verificado)*

Uma tabela com **mais de um campo por posição** (posição, velocidade, cor…)
costuma ser guardada em colunas paralelas: um vetor por campo, todos com a
mesma contagem. `buffer` e `slice` têm um elemento por posição e não cobrem
isso. `extent struct` declara o conjunto e liga cada coluna ao seu controle de
extensão, para que o acesso seja verificado.

```keel
module game;

constexpr size_t MAX = 4;

extent struct position [len, MAX] {   // [contagem, capacidade]
    array f32 x[MAX];                 // coluna embutida: vetor C de dimensão MAX
    array f32 y[MAX];
    size_t len;                       // a contagem é um campo comum
};

extent struct particles [len, cap] {
    array f32 *vx;                    // coluna por ponteiro: o programa fornece o espaço
    size_t len, cap;
};

pub f32 sum_x(struct position *p) {
    f32 t = 0;
    for (size_t i = 0; i < p->len; i++) t += p->x[i];
    return t;
}
```

- O grupo `[len, MAX]` diz que `len` é a **contagem** (um campo do struct) e
  `MAX` a **capacidade** (outro campo, um `constexpr` ou um literal decimal).
  Um `extent` pode ter várias dimensões, da externa para a interna:
  `[h, H] [w, W]`, com acesso `img.r[i, j]`.
- Uma coluna é marcada com `array`; os demais campos são comuns. O tipo é
  usado como `struct position`.
- Colunas embutidas (`array T x[MAX]`) e por ponteiro (`array T *x`) não se
  misturam na mesma declaração. A embutida exige capacidade constante.
- keel **não gera verbos nem inicializa, aloca ou mantém** contagem e
  capacidade: isso é do programa. O `extent` só emite o struct como escrito e
  verifica o acesso.

O acesso `p->x[i]` é traduzido para uma função de acesso gerada, que também
carrega a verificação:

```c
static inline f32 *game_position_x_ptr(struct game_position *p, size_t i0) {
    KEEL_CHECK(i0 < p->len && p->len <= game_MAX, "extent-index-out-of-bounds");
    return &p->x[i0];
}
/* … */
t += *game_position_x_ptr(p, i);
```

A verificação é `índice < contagem` e `contagem <= capacidade`: um índice
dentro da capacidade, mas fora da contagem, também aborta
(`game.k:6: keel: extent-index-out-of-bounds`). Com `--checks=off` a condição
some e o acesso vira o do C. Quando índice e capacidade são decimais
conhecidos, um índice fora da capacidade já é recusado **na tradução**.

Uma coluna cujo elemento é um conjunto de `tags` pode ser operando de `match`
(`match (t->kind[i])`), como no caso 035 do golden.

> Referências: [spec §4.11](keel-spec.md) ·
> [Rationale: `extent`, da recusa à admissão](keel-rationale.md#extent-da-recusa-à-admissão) ·
> [backend §5.15](keel-c-backend.md#515-extent).

---

## 7. O `cgen` por dentro: opções, build e diagnósticos

### 7.1 Formas de invocar

```sh
cgen -I src -c src/main.k -o main.o -O2 -Wall   # compila um módulo
cgen main.o geom.o -o prog                       # sem .k na linha: só liga
cgen -I src ola.k -o ola                         # módulo com entrada: compila e liga
cgen --stop-after=gen -I src --dest-dir gen src/mod.k   # só vê o C
```

- **Um fonte `.k` por invocação.** Fontes `.c`, `.o` e `.a` na mesma linha
  passam direto ao compilador C.
- **`-c` compila uma unidade**: escreve o `.c` do módulo pedido e os headers
  (`.type.h` e `.h`) dele e de tudo o que ele importa, nunca o `.c` de um
  módulo importado. *Importar não é compilar.* Cada módulo tem a sua própria
  invocação.
- **A entrada do programa**: se a invocação liga e o `.k` tem função de
  entrada pública, o `main` do C é gerado sozinho. `--main <módulo>` escolhe a
  entrada explicitamente; o argumento é nome de módulo, não caminho.
- **Raízes de módulo**: `-I <dir>` (repetível, a ordem importa). O `.k` tem de
  estar sob exatamente uma raiz, e o caminho relativo concordar com o `module`.

### 7.2 Opções próprias

Nunca chegam ao compilador C; todo o resto da linha vai a ele, na ordem.

| Opção | Efeito | Padrão |
| --- | --- | --- |
| `-I <dir>` | raiz de módulos (também repassada ao `cc`) | `.` |
| `--dest-dir <dir>` | raiz da saída gerada | `./gen` |
| `--stop-after=<lex\|parse\|gen>` | para após a fase; `gen` não chama o `cc` | não para |
| `--main <módulo>` | gera o `main` do C chamando a entrada do módulo | automático ao ligar |
| `--instance "<M.mod> <args>"` | compila uma instância, no lugar de um `.k` | — |
| `--checks=<on\|off>` | `off` passa `-DKEEL_CHECKS=0`; o C gerado é o mesmo | `on` |
| `--line=<on\|off>` | emite `#line` apontando para o `.k` | `on` |
| `--cc=<programa>` | compilador C a invocar | `cc` |
| `--profile=<auto\|c11\|c23>` | padrão C do gerado; `auto` lê o `-std=` | `auto` |
| `--parallel-lowering=<auto\|serie\|openmp>` | mecanismo de `parallel` | `auto` |
| `--base-dir <dir>` | raiz da base | `<exe>/../lib/base` |
| `-f` | reescreve o gerado mesmo idêntico | desligado |
| `--cgen-version`, `--cgen-help` | versão e ajuda do cgen | — |

Lidas sem serem retiradas: `-I`, `-std=` (perfil), `-fopenmp` (lowering) e
`-MMD`/`-MD`/`-MF`/`-MT`/`-MQ` (depfile). Não há arquivo de configuração nem
variável de ambiente: a saída depende só da linha de comando.

### 7.3 O que sai, em detalhe

Para o programa do §3.10 *(verificado)*:

```plain
gen/main_app_stats.c            ← o main do C (só ao ligar, ou com --main)
gen/app/app_stats.c             ← o módulo
gen/app/app_stats.h             ← interface pública
gen/app/app_stats.type.h        ← tipos do módulo
gen/keel.h, gen/keel.type.h     ← prelúdio: i8…u64, KEEL_CHECK, keel_index…
gen/keel/keel_arena.{h,type.h}
gen/keel/keel_buffer_i32.{h,type.h}     ← a instância buffer i32
gen/keel/keel_slice_i32.{h,type.h}      ← a instância slice i32
gen/keel/keel_outcome_*.{h,type.h}      ← instâncias que a base usa por dentro
```

- **`.type.h`** guarda os tipos (`typedef struct keel_slice_i32 { size_t len; i32 *ptr; } …`);
  **`.h`** guarda protótipos e funções `inline`; **`.c`** guarda os corpos.
- **Cada instância tem os seus arquivos**: `keel_buffer_i32`, `keel_slice_i32`.
  É o preço da generalidade sem runtime: um `buffer u8` e um `buffer i32` não
  compartilham código.
- **O código da base é copiado como fonte** para o C gerado do seu projeto.
  Por isso a base tem uma exceção de licença: o seu programa não é arrastado ao
  copyleft por transitividade de transpilação (veja o README).
- **`#line`**: o C aponta para a linha do `.k`. Erros do compilador C e o
  depurador falam em `.k`, e `--line=off` desliga.
- **Idempotência**: os headers são determinísticos e escritos de forma atômica,
  sem tocar arquivo idêntico.

### 7.4 Verificações em tempo de execução

O C gerado tem `KEEL_CHECK(cond, "id")` em índice de `array`, `tag-out-of-range`,
alvo de `routine.par` e afins: imprime `arquivo:linha: keel: id` e aborta.
`--checks=off` desliga **sem mudar o C gerado**, só passa `-DKEEL_CHECKS=0`
ao compilador C; com a verificação desligada a condição não é avaliada.

### 7.5 Em um build

```make
CC      = cgen
KFLAGS  = -I src
OBJS    = $(SRCS:.k=.o)

%.o : %.k
	$(CC) $(KFLAGS) $(CFLAGS) -MMD -c $< -o $@

prog: $(OBJS)
	$(CC) $^ -o $@

-include $(OBJS:.o=.d)
```

O depfile (`-MMD`) lista, numa regra só, o que o compilador C reporta mais
todo `.k` alcançável por `import`: editar um módulo importado refaz quem
depende dele. O `cgen` acrescenta `-I <dest-dir>` à chamada do `cc`.

#### Um Makefile completo, misturando keel e C

O esqueleto acima serve a um programa só de `.k`. Num projeto com `.k` e `.c`
(`src/main.k` com a entrada pública, outros módulos em `src/`, `.c` puros ao
lado), o Makefile abaixo foi testado com o `cgen` e o `gcc`:

```make
PRJ    := $(notdir $(CURDIR))
SRCDIR := src
OBJDIR := obj
GENDIR := gen
MAIN   := main

CC     := cgen          # o driver; o compilador C de verdade é o CCC
CCC    := gcc
CFLAGS := -std=c2x -I$(SRCDIR) -Wall -Wextra -g -O0
LDLIBS := -lm

ALL_K  := $(shell find $(SRCDIR) -name '*.k')
# genérico = cabeçalho 'module nome dim|tags|type ...;' (não compila sozinho)
GEN_K  := $(shell grep -lE '^module[[:space:]]+[A-Za-z0-9_.]+[[:space:]]+(dim|tags|type)[[:space:]]' $(ALL_K) /dev/null)
K_SRCS := $(filter-out $(SRCDIR)/$(MAIN).k $(GEN_K),$(ALL_K))
C_SRCS := $(shell find $(SRCDIR) -name '*.c')
OBJS   := $(patsubst $(SRCDIR)/%.k,$(OBJDIR)/%.o,$(K_SRCS)) \
          $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(C_SRCS))

KGEN := $(CC) --cc=$(CCC) --dest-dir $(GENDIR) -I $(SRCDIR) $(CFLAGS)

all: $(PRJ)

# um .k por invocação; -c só compila (não gera o main do C)
$(OBJDIR)/%.o: $(SRCDIR)/%.k
	@mkdir -p $(dir $@)
	$(KGEN) -MMD -c $< -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CCC) $(CFLAGS) -MMD -c $< -o $@

# o módulo de entrada compila e liga de uma vez (é ele que gera o main do C)
$(PRJ): $(SRCDIR)/$(MAIN).k $(OBJS)
	@mkdir -p $(OBJDIR)
	$(KGEN) -MMD -MF $(OBJDIR)/$(MAIN).d -MT $@ $< $(OBJS) $(LDLIBS) -o $@

-include $(shell find $(OBJDIR) -name '*.d' 2>/dev/null)

run: $(PRJ)
	./$(PRJ)

clean:
	rm -rf $(OBJDIR) $(GENDIR) $(PRJ)

.PHONY: all run clean
```

- **`CC := cgen` e `--cc=$(CCC)`:** o `cgen` substitui o `gcc` na linha; o
  compilador C real vai em `--cc`. Os `.c` puros usam o `$(CCC)` direto.
- **Só o módulo de entrada liga:** com `-c` o `cgen` não gera o `main` do C.
  Por isso `main.k` fica fora de `K_SRCS` e entra na linha de ligação, junto
  dos `.o` (um `.k` mais `.o`/`.c` na mesma linha é permitido).
- **Genéricos ficam fora de `K_SRCS`:** um módulo genérico declara parâmetros
  no cabeçalho (`module box type T;`, `module m dim N;`, `tags`), e
  `cgen box.k` sobre ele é `generic-source-without-instance`. O `grep` os
  separa (e só vê o cabeçalho escrito em uma linha). O genérico entra no build
  por uso (o `instance` num `.k` comum) ou por `--instance`, com uma regra à
  mão: `obj/coll_stack_i32.o: ; $(KGEN) -c --instance "coll.stack i32" -o $@`.
- **`-MMD`** em todas as receitas; no módulo de entrada, `-MF`/`-MT`
  explícitos, para o depfile não colidir com o do alvo final.
- **Chamar módulo importado:** `import net.util as util;` e `util.twice(…)`.

### 7.6 Bibliotecas: fonte, C e exportar para C

keel é uma linguagem de **código-fonte**: um módulo genérico, uma instância e
os papéis dos verbos existem a partir do `.k`, e um binário não os carrega. Por
isso há três situações, e cada uma tem o seu caminho.

**1. Uma biblioteca keel: fonte e `-I`.** É o caso normal. A biblioteca é uma
árvore de `.k`; quem a usa a põe numa raiz de busca e a importa.

```sh
cgen -I src -I ../hull/coll/src app.k -o app      # (verificado)
```

```keel
import coll.stack as stack types;      // `types` traz o tipo `stack`; os verbos ficam em `stack.…`
```

Não há nada a instalar nem a ligar: *importar não é compilar* (§7.1). Os
módulos genéricos são `inline` e seguem no `.h` de quem os instancia; os não
genéricos compilam junto com o programa, ou num `.o` à parte, como no §7.5. As
bibliotecas de suporte mantidas pelo projeto estão no repositório `hull`, uma pasta
por biblioteca (`coll`, `str`, `matrix`, `tensor`), e as de terceiros ficam no repositório de cada autor.

**2. Uma biblioteca C dentro de um programa keel: `import_c` e `-l`.** O header
entra por `import_c`, e a ligação é a do `cc`: o que o cgen não reconhece
atravessa na linha, na ordem em que foi escrito.

```keel
import_c <math.h>;
pub int main(void) { return sqrt(16.0) == 4.0 ? 0 : 1; }
```

```sh
cgen -I src app.k -lm -o app                 # (verificado)
cgen -I src app.k -L deps -l z -o app        # `-L dir` e `-l nome` com valor separado
cgen -I src app.k deps/libgeom.a -o app      # um .a pelo caminho
```

Ao ligar, o cgen põe os `.c` que gerou **antes** dos `.a`, `.so`, `-l`, `-L` e
`-Wl,` da linha, seja qual for a posição em que você os escreveu: o ligador só
resolve um `.a` contra o que veio antes dele. *(Desde a 0.4.0. Na 0.3.0 a
biblioteca ia antes dos `.c` gerados e a ligação falhava com `undefined
reference`; os contornos eram passar o `.o` em vez do `.a`, ou escrever
`-Wl,--whole-archive libx.a -Wl,--no-whole-archive`.)*

Os `.o` não dependem da ordem. Dentro de um `Makefile`, as bibliotecas vão em
`LDLIBS`, depois do `.k` de entrada, como no §7.5.

**3. Exportar de keel para quem usa C.** O cgen escreve um `.h` e um `.type.h`
para cada módulo, sob o `--dest-dir`, e um `.c` com `-c`. Um programa em C puro
usa o resultado como qualquer biblioteca C:

```sh
cgen -I src --dest-dir build/gen -c src/geom/vec.k -o build/vec.o
ar rcs libgeom.a build/vec.o
```

```c
#include "geom/geom_vec.h"                 /* sob -Ibuild/gen */
int main(void) { return geom_vec_twice(21) == 42 ? 0 : 1; }
```

```sh
gcc -Ibuild/gen app.c libgeom.a -o app     # (verificado)
```

Para distribuir, entregue o `.a` e **toda** a árvore de headers do
`--dest-dir` (a base de apoio, `keel.h` e `keel.type.h`, vai junto). O `.a` leva
só os módulos não genéricos e as instâncias que você pediu por `instance` ou
`--instance`; `--profile`, `--line` e `--parallel-lowering` mudam o C gerado,
então a árvore de headers e o `.a` têm de sair da mesma invocação.

**O que um `.a` não faz.** Um programa *keel* que importe um módulo (`import
geom.vec as vec;`) precisa do `.k` do módulo: sem ele, `module-not-found`. O
`.a` só entra na ligação. Quem escreve keel e quer usar a biblioteca com os
verbos qualificados, os papéis e os protocolos usa o caminho 1; usá-la como C
(`import_c "geom/geom_vec.h"`) funciona, mas só enxerga símbolos C.

### 7.7 Diagnósticos e código de saída

O formato é o do gcc, com a posição no `.k` (nunca no gerado) e o nome estável
do diagnóstico entre colchetes:

```plain
src/app/bad.k:11:13: error: `p` is used after `reset` invalidated the storage it comes from [child-region-after-invalidation]
```

`-Wno-<nome>` silencia um `warning` ou `info` da linguagem (`error` não se
desliga); `-Werror` torna `warning` em parada. É assim que se cala o `info`
`injected-names`, que lista o que `types` injetou, e o `warning`
`c-type-spelling`, que diz o tipo keel de um `unsigned char` escrito como argumento. `-W…` com nome que não é de
keel passa ao compilador C.

| Código | Situação |
| --- | --- |
| 0 | sucesso, com ou sem `warning` |
| 1 | pelo menos um `error` da linguagem; nada foi escrito |
| 2 | erro da ferramenta (invocação) |
| *n* | o compilador C saiu com *n* ≠ 0 (por sinal *s*, 128+*s*) |

Erros de invocação, todos com código 2 e sem posição: `multiple-sources`,
`generic-source-without-instance`, `invalid-instance`, `source-not-found`,
`source-outside-roots`, `module-not-found`, `missing-entry-point`,
`invalid-option`, `write-failure`.

### 7.8 Limites do cgen

Toda implementação tem limites, e os do `cgen` não são da linguagem: a spec
(§6.4) manda que o esgotamento de capacidade saia como `implementation-limit`,
com o limite, o valor e a configuração a ajustar, nunca como erro de sintaxe.
A tabela combina limites configurados e medições de 2026-11-23 no build de
desenvolvimento. Os testes de escala originais usaram uma arena de 64 MiB.

| Limite | Passa até | Ao passar disso |
| --- | --- | --- |
| Bytes de C por linha física do fonte | 1024 (uma linha com `defer` na mesma linha: 1014 de fonte) | `implementation-limit`, com a linha do `.k`: quebre a linha de origem |
| Itens de um `tags` | 128 (numa linha só, cerca de 62) | `tags-limit-exceeded` |
| Binders por lista (`dim`, `tags`, `type`) | 8 em cada lista | `implementation-limit` (texto genérico, sem nomear a lista) |
| Delimitadores aninhados (`( [ {`) | 255 níveis | `implementation-limit` no 256º |
| Modificadores aninhados (`buffer buffer … i32`) | 9 níveis | `instance-depth` no 10º |
| Nome gerado de instância | 215 caracteres | `name-too-long` no 216º (era 255 até a 0.3.0; o nome é também o do arquivo) |
| Identificador escrito pelo usuário | sem teto próprio | o limite de 215 vale só para nomes gerados |
| `extent`: grupos `[k, n]` | 4 | `extent-limit-exceeded` no 5º |
| `extent`: colunas `array` | 8 | `implementation-limit` |
| `match`: rótulos | cerca de 14 com nomes curtos, 9 com nomes de 27 caracteres | `implementation-limit`: o teto é o texto das edições da linha do `match` (2048 bytes) |
| `defer [now …]`: entradas | 8 | `implementation-limit` |
| `parallel`: capturas | 16 | `implementation-limit` |
| `protocol`: itens | 16 | `implementation-limit` no 17º |
| `protocol`: parâmetros de um verbo, com o receptor | 8 | `implementation-limit` no 9º |
| `x[i, j, …]`: índices | 8 | `implementation-limit` no 9º |
| `#include` por arquivo gerado | 32 imports de tipos | `implementation-limit` no 33º |
| Variáveis locais de uma função | 128 | `implementation-limit` |
| Variáveis globais de um arquivo | 127 | `implementation-limit` (a posição aponta a primeira) |
| Declaradores de um `array` no topo | 8 | `implementation-limit` no 9º |
| Parâmetros de função | sem recusa até 18 (30 num módulo genérico) | — |
| Nomes num `typedef`, dimensões de um `array`, estrelas de um declarador | sem recusa até 30, 11 e 300 | — |
| Constante de texto numa linha sem construção keel | 10 000 bytes | — |
| Módulos importados num programa | depende da memória usada por módulo | `implementation-limit` (arena) |
| Argumentos repassados ao compilador C | 256 (cerca de 127 pares `-I`) | `implementation-limit`; ajuste `CGEN_CLI_ARGS_CAP` ao compilar o cgen |
| Raízes de busca (`-I`) | 128 | `implementation-limit`; na prática o limite de argumentos vem antes |
| Memória do cgen | 256 MiB por invocação | `implementation-limit`; ajuste `CGEN_ARENA_CAPACITY` ao compilar o cgen |
| Entradas de `routine.mask` | 64 | `mask-above-64-slots` (em execução, em debug) |

No Windows o caminho inteiro de um arquivo gerado tem 260 caracteres por padrão (salvo com `LongPathsEnabled`), então um `--dest-dir` profundo pode estourar antes do teto de 215 do nome: prefira um destino curto.

No teste de escala do build de desenvolvimento, o tempo de geração cresceu
com o quadrado do número de linhas: 1 000 funções em 0,5 s, 4 000 em 7 s
e 10 000 em 42 s. Um arquivo gerado por máquina deve ser
dividido em módulos. Os estudos E01 a E03 (`achados/`) tratam das arestas acima.

> Referências: [cgen-tool-spec](cgen-tool-spec.md) ·
> [backend](keel-c-backend.md) · [`tools/cgen/diag-messages.md`](tools/cgen/diag-messages.md).

---

## 8. Referência da API da base

A base tem 16 módulos: o prelúdio `keel` (tipos primitivos e protocolos) e
15 módulos `keel.*`. Nenhum módulo `keel.*` é importado implicitamente: só o
prelúdio. O contrato completo — regras, erros, casos especiais — está em
[`keel-spec.md` capítulo 5](keel-spec.md#5-protocolos-e-módulos-da-base); esta
referência resume e remete para lá. Para a fonte das funções, veja
[`base/`](base/) ou, condensado,
[`keel-llm-context.md`](keel-llm-context.md#3-a-api-da-base). O
que vem depois da base (v1, v2+) está, sem valor normativo, em
[`design/possibilidades.md`](design/possibilidades.md).

### 8.1 Convenção de grafia da base

| O que a base declara | Grafia |
| --- | --- |
| tipos, modificadores, verbos | minúscula — `arena`, `slice`, `corot`, `has_next` |
| conjuntos de tags | maiúscula inicial — `Status` |
| constantes de tag e de enum | caixa alta — `SUCCESS`, `ONGOING`, `FAILED` |

### 8.2 `keel.arena` — memória por região

Um bloco linear: `alloc` avança um topo alinhado; `mark`/`restore` voltam a
um ponto; `reset` esvazia tudo. Não há `free` individual — a invalidação é
por região inteira.

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `arena.from_array(a, v)` | `bool` | usa como região o `array u8` `v` |
| `arena.from_parent(a, pai, n)` | `bool` | reserva `n` bytes no pai, usa como região da filha |
| `arena.from_memory(a, p, n)` | `bool` | usa como região os `n` bytes externos em `p` |
| `arena.alloc(a, T, n)` | `T *` | reserva `n` objetos de `T`; `NULL` sem espaço |
| `arena.alloc(a, n, sz, al)` | `void *` | forma crua: `n` objetos de `sz` bytes, alinhados a `al` |
| `arena.mark(a)` | `size_t` | topo atual |
| `arena.restore(a, m)` | — | volta ao topo `m` |
| `arena.reset(a)` | — | volta ao topo zero |
| `arena.length(a)` | `size_t` | bytes ocupados |
| `arena.capacity(a)` | `size_t` | capacidade total |
| `arena.generation(a)` *(desde 0.4.0)* | `size_t` | contador que sobe em `reset`, `restore` e cada construtor — nunca em `alloc`/`mark` |

Essenciais: toda `arena` sem inicializador nasce `{0}` (vazia, capacidade
zero); `reset`/`restore` não devolvem memória ao sistema nem limpam
objetos; resetar o pai invalida as filhas e tudo que delas deriva,
transitivamente; `arena` não sincroniza entre threads — recorte uma arena
por worker antes de um `parallel`. `generation` existe para outro módulo
guardar uma cópia e, depois, perguntar a O(1) se esta arena já se moveu
desde então — é o que `keel.pool` faz (§8.9); ler o campo direto, em vez do
verbo, é `instance-field-access`. Contrato completo, erros e casos
especiais: [spec §5.2](keel-spec.md#52-keelarena).

### 8.3 `keel.buffer`, `keel.slice`, `keel.range`, `keel.array`

Quatro módulos para a mesma família de problema — sequência, trecho,
intervalo, vetor cru — com os mesmos protocolos de acesso, cursor e
partição.

- **`buffer T`** — sequência de comprimento variável, com dono do
  armazenamento (`byref`: sempre por ponteiro).
- **`slice T`** — trecho de extensão fixa, vista sobre armazenamento de
  outra coisa; passa por valor (não é `byref`).
- **`range`** — intervalo meio-aberto de `size_t`; sem `ptr` nem cursor,
  porque não guarda elemento.
- **`keel.array`** — a família de verbos sobre um `array T` unidimensional
  comum (não é tipo nem modificador: a instância é escolhida pelo tipo do
  elemento).

#### `buffer`

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `buffer.of(v)` | `buffer T` | sobre o `array` `v`, cheio |
| `buffer.of(p, n)` | `buffer T` | cheio, sobre `n` elementos em `p` |
| `buffer.from(p, cap)` | `buffer T` | vazio, sobre `cap` elementos em `p` |
| `buffer.length(b)`, `buffer.capacity(b)` | `size_t` | em uso, reservado |
| `buffer.get(b, i)`, `buffer.set(b, i, v)` | `T`, — | lê/escreve o elemento `i` |
| `buffer.ptr(b)`, `buffer.ptr(b, i)` | `T *` | início, ou endereço do elemento `i` |
| `buffer.push(b)`, `buffer.push(b, v)` | `T *` | acrescenta; `NULL` se cheio |
| `buffer.pop(b)` | `T *` | retira o último; `NULL` se vazio |
| `buffer.clear(b)` | — | comprimento zero, mesma capacidade |
| `buffer.at(b, i)` | `outcome T` | elemento `i`, ou `NONE` fora do comprimento, em toda build |
| `buffer.as_slice(b[, a, c \| r])` | `slice T` | vista do comprimento atual, de `[a,c)`, ou dos limites de um `range` |
| `buffer.clone(a, b)` | `outcome buffer T` | cópia em uma `arena` |

#### `slice`

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `slice.from(T, p, n)` | `slice T` | vista crua dos `n` elementos em `p` |
| `slice.of(x[, a, c \| r])` | `slice T` | vista de qualquer `Sliceable` (`buffer`, `slice`, `array`, ou tipo do programa) |
| `slice.length(s)` | `size_t` | elementos da vista |
| `slice.get(s, i)`, `slice.set(s, i, v)` | `T`, — | lê/escreve o elemento `i` |
| `slice.ptr(s)`, `slice.ptr(s, i)` | `T *` | início, ou endereço do elemento `i` |
| `slice.at(s, i)` | `outcome T` | elemento `i`, ou `NONE` fora do comprimento |
| `slice.clone(a, s)` | `outcome slice T` | cópia em uma `arena` |

#### `range`

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `range.of(a, b)`, ou `a..b` | `range` | intervalo `[a, b)`; invertido vira vazio |
| `range.first(r)`, `range.limit(r)` | `size_t` | os limites |
| `range.length(r)` | `size_t` | `limit - first` |
| `range.get(r, i)` | `size_t` | `first + i` |

#### `keel.array`

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `array.length(v)` | `size_t` | a extensão do binder |
| `array.get(v, i)`, `array.set(v, i, x)` | `T`, — | lê/escreve o elemento `i` |
| `array.ptr(v)`, `array.ptr(v, i)` | `T *` | início, ou endereço do elemento `i` |
| `array.as_slice(v, a, b)` | `slice T` | vista de `[a, b)` |
| `array.at(v, i)` | `outcome T` | elemento `i`, ou `NONE` fora da extensão |

`begin`, `has_next`, `next` e `partition` existem nos quatro (menos `ptr`e
cursor em `range`), mas o programa não os chama: quem chama é `walk` e
`parallel`. Nenhuma operação de `buffer`/`slice` invalida nada por si — a
invalidação vem de quem é dono do armazenamento (uma `arena`, por exemplo),
e se propaga por procedência (`parent`/`child`): uma fatia de um `buffer`
clonado numa `arena` fica inválida quando essa `arena` reseta. Contrato
completo, papéis de procedência, erros e casos especiais:
[spec §5.3](keel-spec.md#53-keelbuffer-keelslice-keelrange-e-keelarray).

### 8.4 `keel.tagged` — valor rotulado por um conjunto declarado

```keel
module keel.tagged tags E type T;
pub modifier tagged { i32 tag; T value; }
```

| Chamada | Devolve | O que faz | Com `T` `void` |
| --- | --- | --- | --- |
| `tagged.tag(t)` | `E` | etiqueta corrente | disponível |
| `tagged.value(t)` | `T` | cópia do valor | omitido |
| `tagged.mark(t, E)` | — | escreve a etiqueta, preserva o valor | disponível |
| `tagged.set(t, E, v)` | — | escreve etiqueta e valor | omitido |

Atende `Taggable` (`tag`), o que permite `match` direto sobre um
`tagged`. Com argumento `void`, o campo de valor e os verbos que o
mencionam somem por conta própria — não há forma especial a escrever.
Contrato completo: [spec §5.4](keel-spec.md#54-keeltagged).

### 8.5 `keel.outcome` e `keel.corot` — os dois formatos de resultado

Dois modificadores para dois problemas diferentes, que por isso **não** são
intercambiáveis:

- **`outcome T`** — resultado **final**, de dois estados (válido/falha), com
  um valor associado de tipo `T`. É o que uma função normal devolve.
- **`corot`** — estado **cooperativo**, de três estados, sem valor
  associado. É o que uma função que se chama em ciclos devolve; o valor que
  ela produz viaja pelo contexto (um parâmetro), não pelo retorno.

| Código | `outcome` | `corot` |
| --- | --- | --- |
| `< 0` | falha ou ausência (`failed`) | sucesso (`ok`) |
| `= 0` | resultado válido (`ok`) | andamento (`ongoing`) |
| `> 0` | falha ou ausência (`failed`) | falha cooperativa (`faulted`) |

#### `outcome`

| Chamada | Devolve | O que faz | Com `T` `void` |
| --- | --- | --- | --- |
| `outcome.win(r)` | `outcome T` | código zero, valor preservado | disponível |
| `outcome.win(r, v)` | `outcome T` | código zero, valor `v` | omitido |
| `outcome.fail(r, c)` | `outcome T` | código `c` (≠ 0), valor preservado | disponível |
| `outcome.none(r)` | `outcome T` | código `outcome.NONE`, valor preservado | disponível |
| `outcome.ok(r)`, `outcome.failed(r)` | `bool` | sucesso, falha |
| `outcome.code(r)` | `i32` | o código |
| `outcome.value(r)` | `T` | cópia do valor | omitido |
| `outcome.value(r, v)` | — | escreve só o valor | omitido |

Extração do valor é **sempre explícita** (`outcome.value(r)`); nunca há
conversão automática — é o tema do exemplo 4 do README.

#### `corot`

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `corot.win(r)` | `corot` | escreve `SUCCESS` |
| `corot.again(r)` | `corot` | escreve `ONGOING` |
| `corot.fault(r, c)` | `corot` | código de falha `c` (> 0) |
| `corot.ok(r)`, `corot.ongoing(r)`, `corot.faulted(r)` | `bool` | consulta |
| `corot.code(r)` | `i32` | o código |
| `corot.tag(r)` | `Status` | `SUCCESS`/`ONGOING`/`FAILED`, para `match` |

Os cinco produtores (`win`, `fail`, `none`, `again`, `fault`) ajustam o
objeto recebido e devolvem a cópia ajustada — por isso `return corot.win(r);`
funciona numa linha. Contrato completo:
[spec §5.5](keel-spec.md#55-keeloutcome-e-keelcorot).

### 8.6 `keel.routine` — composição cooperativa sobre uma tabela

```keel
array routine.slot Ctx steps[3] = {
    { .f = prepare, .ctx = &ctx },
    { .f = measure, .ctx = &ctx },
    { .f = write,   .ctx = &ctx },
};
outcome u32 r = routine.par(slice.of(steps), 2);
```

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `routine.seq(s)` | `outcome u32` | executa os slots em sequência; a primeira falha encerra |
| `routine.par(s, alvo)` | `outcome u32` | executa em ciclos, até a política de `alvo` se resolver |
| `routine.mask(s)` | `u64` | bit `i` ligado quando o slot `i` terminou em `SUCCESS` |
| `routine.state(slot)` | `corot` | estado final do slot |
| `routine.code(slot)` | `i32` | código do estado |

Uma **participante** é uma função `corot (*)(C *ctx)`; o que ela produz
viaja pelo `ctx`, não pelo retorno. `par` chama, em cada ciclo, todo slot
ainda `ONGOING`; a política (`alvo`, um `u32`: zero = todos, `1` = basta um sucesso, `N` =
`N` sucessos, com `N` literal ou constante e `N` ≤ número de slots) é julgada
**ao fim** do ciclo, então mais slots podem terminar do que o mínimo pedido naquele ciclo.
`ALL` e `ANY` são palavras de política do bloco `parallel` (§3.9), não
constantes: em `routine.par` escreve-se o número (`0` e `1`). Não há threads:
`par` é cooperativa, não paralela. Contrato completo:
[spec §5.6](keel-spec.md#56-keelroutine).

### 8.7 `keel.parallel` — o símbolo de controle de um bloco `parallel`

```keel
parallel update ALL (size_t w : 0..4; slice i32 part : xs) { /* … */ }
if (parallel.failed(update)) handle();
```

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `parallel.interrupted(n)` | `bool` | pedido de interrupção ativo (só definido *dentro* do worker) |
| `parallel.ok(n)` | `bool` | a política foi satisfeita |
| `parallel.failed(n)` | `bool` | algum worker terminou por `fail` |
| `parallel.wins(n)` | `u32` | quantos workers terminaram por `win` |

`n` é o nome que o próprio bloco `parallel` declara — o programa não cria
esse símbolo, só o consulta. `parallel` não percorre o contêiner por si:
chama `partition` uma vez por worker, e o corpo escolhe como percorrer a
parte (tipicamente `walk`). Contrato completo:
[spec §5.7](keel-spec.md#57-keelparallel).

#### Papéis dos verbos da base

Os verbos têm os papéis abaixo; a tabela faz parte das assinaturas
([spec §5.3](keel-spec.md#53-keelbuffer-keelslice-keelrange-e-keelarray)).

| Verbo / família | Parâmetro `parent` | Produto `child` |
| --- | --- | --- |
| `buffer.ptr`, `slice.ptr` | receptor | retorno |
| `buffer.as_slice`, `slice.as_slice`, `array.as_slice` | receptor / vetor | retorno |
| `buffer.begin`, `slice.begin` | receptor | cursor |
| `buffer.next`, `slice.next` | receptor | endereço |
| `*.partition` | receptor | parte |
| `slice.of` | origem | vista |
| `buffer.of(v)` sobre `array` | vetor | buffer |
| `buffer.clone`, `slice.clone` | arena de destino | resultado |
| `buffer.push`, `buffer.pop` | receptor | endereço |


### 8.8 `keel.bitbuffer`, `keel.bitslice`, `keel.bits` — elementos de `W` bits *(desde 0.4.0)*

O par de `buffer`/`slice` para elementos que não ocupam um tipo inteiro:
pesos quantizados em 4 bits, estados em 3, um conjunto de presença em 1. O
`W` é o `dim` do módulo, e o `T` é só o tipo com que se lê e se escreve; o
armazenamento é sempre `u8`, com o elemento `i` nos bits `[i*W, (i+1)*W)`,
do bit menos significativo.

```keel
import keel.bitbuffer as bitbuffer types;
import keel.bitslice  as bitslice  types;

bitbuffer(4) u8 weights = bitbuffer.make(a, 1024);   // 512 bytes, na arena a
bitbuffer.push(weights, 9);
u8 w = bitbuffer.get(weights, 0);
bitslice(4) u8 row = weights[16..32];                // vista, sem cópia
foreach (u8 q, size_t i : row) acc += q;             // por valor: elemento não tem endereço
```

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `bitbuffer.make(a, cap)` | `bitbuffer(W) T` | aloca `ceil(cap*W/8)` bytes na arena `a`; vazio |
| `bitbuffer.from(&p[0], cap)`, `bitbuffer.of(&p[0], n)` | idem | sobre `u8 *`; vazio ou cheio |
| `length`, `capacity`, `bytes` | `size_t` | em elementos; `bytes` é o tamanho do armazenamento |
| `get(b, i)`, `set(b, i, v)` | `T`, — | lê e escreve; `v` tem de caber em `W` bits |
| `push(b, v)`, `pop(b)` | `bool`, `outcome T` | acrescenta e retira |
| `at(b, i)` | `outcome T` | verificado em toda build |
| `as_slice`, `x[a..b]`, `clone`, `partition` | como em `buffer` | a vista é `bitslice(W) T` |

Três diferenças em relação a `buffer`: não há `ptr` nem `walk` (o elemento
não tem endereço), o `foreach` é só por valor, e `partition` entrega partes
que nunca dividem um byte, de modo que `parallel` pode escrever em partes
distintas sem corrida de dados. `keel.bits` guarda o empacotamento
(`read`, `write`, `bytes`) e serve também a quem lê bytes de um arquivo.
`T` é inteiro sem sinal ou `bool`, e `W` cabe nos bits de `T`; fora disso, o
compilador C recusa com `bitbuffer-width-invalid`. Contrato completo:
[spec §5.8](keel-spec.md#58-keelbitbuffer-keelbitslice-e-keelbits-desde-040).

### 8.9 `keel.pool`, `keel.entity` — índice geracional sobre um alocador de slots *(desde 0.4.0)*

Um alocador de slots de **capacidade fixa**, com liberação **individual**
verificada por geração — o que a arena não oferece: `arena.reset` só devolve
tudo de uma vez. `entity` é a referência a um slot, por índice e geração, e
não tem parâmetro de tipo: a mesma `entity` serve a qualquer `pool T`.

```keel
import keel.pool    as pool    types;
import keel.entity  as entity  types;
import keel.arena   as arena   types;
import keel.outcome as outcome types;

pool struct Particle p;
pool.from_arena(p, a, 1024);        // 1024 slots, de uma vez; não há realloc
outcome entity r = pool.alloc(p);
if (outcome.ok(r)) {
    entity e = outcome.value(r);
    struct Particle *ref particle = pool.ptr(p, e);   // debug: confere a geração
    particle->x = 0;
    pool.free(p, e);                                  // devolve o slot; e, consumido, fica inválido
}
```

| Chamada | Devolve | O que faz |
| --- | --- | --- |
| `pool.from_arena(p, a, cap)` | `bool` | reserva `cap` slots na arena `a`; `false` sem espaço, capacidade fica zero |
| `pool.alloc(p)` | `outcome entity` | toma um slot livre; `NONE` se não há nenhum — o `pool` cheio não realoca |
| `pool.free(p, e)` | — | devolve o slot de `e` à lista livre; `e` é `consumes` |
| `pool.reset(p)` | — | invalida todo `entity` distribuído antes dele; devolve a capacidade inteira |
| `pool.ptr(p, e)` | `T *` | endereço do slot; a geração é verificada em debug, como `buffer.ptr` |
| `pool.at(p, e)` | `outcome T` | cópia do slot, verificada em toda build, como `buffer.at` |
| `length(p)`, `capacity(p)` | `size_t` | slots em uso, slots reservados |

Três coisas a ter em mente: **`free` consome o argumento** — usar a mesma
variável depois, no mesmo escopo, é `child-region-after-invalidation`, antes
mesmo de chegar ao compilador C; é por isso que o exemplo acima lê o campo
antes de liberar. **Uma cópia escapa da verificação estática** — `entity e2 =
e; pool.free(p, e2);` deixa `e` "válido" aos olhos da análise, mas `pool.ptr`
e `pool.at` continuam conferindo a geração em execução, e pegam o uso depois
do `free` mesmo assim (é a mesma defesa em duas camadas de toda a §4.12).
**Nada verifica que o `entity` veio deste `pool`**: passar a `ptr`/`at`/`free`
um `entity` de outro `pool` é o programa misturar identidades que a
linguagem não distingue, como indexar um `buffer` com o índice de outro. A
geração é `u32` e satura em `UINT32_MAX` — não volta a zero depois de
`UINT32_MAX` liberações do mesmo slot sem um `reset` entre elas, o cenário
que a verificação de debug existe para pegar.

**A arena de onde o `pool` veio também pode se mover debaixo dele**, e isso
não é a mesma coisa que liberar um slot: `arena.reset`, `arena.restore` ou
reconstruir a mesma variável de arena (`arena.from_array` de novo, por
exemplo) tornam o `pool` inteiro obsoleto, dados e geração dos slots
inclusive. `from_arena` guarda uma cópia de `arena.generation(a)` — um
contador que só sobe nessas três operações, nunca em `alloc` nem em `mark`
— e todo verbo confere essa cópia contra a geração atual, a **O(1)**: um
desvio de ponteiro e uma comparação, nunca um laço proporcional à
capacidade do `pool`. Resetar a arena na mesma função onde o `pool` continua
em uso já é pego em comptime (`child-region-after-invalidation`, porque
`from_arena` faz do `pool` filho da arena); a conferência em execução é o
que resta quando isso escapa da análise — mesma arena, função diferente, ou
uma cópia do `pool` tirada antes. `alloc`, `free`, `reset` e `ptr` conferem
em debug (`pool-region-invalidated`); `at`, que promete nenhum
comportamento indefinido mesmo em release, dobra essa conferência na mesma
condição que já decide `NONE`, sem precisar de `--checks`. Só alcança a
arena **direta**: se ela for filha de outra e a avó for resetada, o `pool`
não percebe — encadear por toda a ascendência deixaria de ser O(1).
Contrato completo: [spec §5.9](keel-spec.md#59-keelpool-desde-040) e
[§5.2](keel-spec.md#52-keelarena), regra 12.

**O que isso garante, e o que não garante** — para não ler mais segurança
do que existe:

| Garante (O(1), a camada que alcançar) | Não garante |
| --- | --- |
| Índice de `entity` fora da capacidade (`ptr` debug, `at` toda build) | `entity` de outro `pool` — misturar os dois não é visto |
| Reuso do mesmo slot depois de `free` (geração do slot) | `alloc`/`free`/`reset`/`ptr` em release (`--checks=off`): só `at` é seguro em toda build |
| A arena de origem ter sido resetada, restaurada ou reconstruída (geração da arena), mesmo fora do alcance do comptime | A arena-avó, se a arena de origem for filha de outra |
| Uso de `p`/`e` depois de uma invalidação reconhecida, **na mesma função**: erro de compilação, antes de rodar | `T` zero-inicializado por `from_arena` |
| A geração de um slot nunca dá a volta de forma perigosa (satura em `UINT32_MAX`) | Sincronização entre threads; overflow do contador da *arena* (`size_t`, nunca verificado); o ponteiro de `ptr` copiado sem `ref`; escrita por C que não passa pelo `pool` |

---

## Ver também

- [`keel-llm-context.md`](keel-llm-context.md) — a fonte das
  mesmas funções, mais a gramática completa; feito para alimentar uma IA,
  mas lê-se também.
- [`README.md`](README.md#keel-por-exemplos) — sete pares keel/C comentados.
- [`keel-spec.md` capítulo 5](keel-spec.md#5-protocolos-e-módulos-da-base) —
  o contrato normativo: regras numeradas, catálogo de erros, casos
  especiais, exemplos com o C gerado.
