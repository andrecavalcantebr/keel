<!--
   FILE: codegen-design.md
   DESC: desenho da emissão
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Sep, 2026
   LICENSE: CC BY-SA 4.0
-->

# codegen — desenho da emissão

**Estado em 2026-12-03:** o emissor está implementado em
`tools/cgen/src/engine/emit/`. A árvore planejada na §2 e a ordem de
implementação da §10 são históricas; os arquivos reais estão no
[mapa de `design/`](README.md) e no diretório do código. Em `0.6.0`, a
reestruturação passou a resolução de `foreach`/`walk` do parser ao emissor por
`KTraversal` (`a6524910`). O backend, o golden e os testes prevalecem sobre
exemplos ou caminhos antigos deste desenho.

> © 2026 Faculdade de Engenharia Elétrica e de Computação, Universidade
> Federal do Amazonas (FEEC/UFAM). Licenciado sob
> [CC BY-SA 4.0](../LICENSE-DOCS.md) ([tradução](../LICENSE-DOCS.pt.md)) —
> plano de implementação, não contrato normativo; o `cgen` e a Base keel têm
> licença própria, ver [`LICENSE.md`](../LICENSE.md). Escrita e revisão
> tiveram auxílio de Claude Opus (Anthropic), sob direção humana.

**Documento de implementação.** Cobre o `engine/emit/` da
[`cgen-tool.md`](cgen-tool.md) §3.1 — a parte do cgen que transforma o que o
parser entendeu nos arquivos que o compilador C vai ler. O contrato do conteúdo
gerado é [`keel-c-backend.md`](../keel-c-backend.md) (o "backend"); o da
linguagem, [`keel-spec.md`](../keel-spec.md). Este documento não acrescenta
regra: ele fixa **como** produzir o que o backend exige, e em que ordem, para
que a implementação não precise reconstruir o raciocínio a cada construção.

Onde **decide** algo que os normativos deixam aberto, a decisão vem marcada
**[E*n*]** e listada na §11.

---

## 1. Escopo

O emissor recebe um módulo já parseado e a tabela de símbolos, e produz de dois
a três arquivos de texto (backend §4.1). Não abre arquivo, não escreve em disco
e não chama o `cc`: devolve buffers ao `tool.c`, que compara e renomeia
(spec da ferramenta §6). Não emite diagnóstico de linguagem — o parser já os
emitiu; os dois que são dele estão na §5.

**A saída é função da entrada, byte a byte** (backend §7.1). Essa é a
propriedade que governa todas as decisões abaixo: onde houver liberdade de
ordem, de espaçamento ou de escolha de nome, a implementação tem que fixar uma,
e a fixação tem que ser escrita aqui ou no backend. Não há "tanto faz".

**O golden é a especificação executável deste documento.** `golden/c23/` e
`golden/c11/` são o que o emissor deve produzir a partir de `base/`, e
`golden/cases/*/expected/` a partir de cada `.k` de caso. Quando este texto e o
golden discordarem, o golden está certo até que alguém decida o contrário e
mude os dois.

---

## 2. Os arquivos

O emissor mora em `engine/emit/` (desenho do cgen §3.1, **[D8]**) e não é um
arquivo só. **[E5] Um `.c` por funcionalidade**, com a mecânica comum em
arquivos próprios.

```plain
engine/emit/
    emit.c        o orquestrador: monta os três arquivos e chama o resto
    writer.c      KWriter — os dois contadores, o #line, o buffer      §8
    mangle.c      nome canônico → símbolo, arquivo, guarda             §5
    layer.c       camadas L0–L3, posicionamento, as quatro seções      §4
    instance.c    fecho, superfície degenerada, emissão de instância   §7
```

E uma por construção, na correspondência com as seções do backend §5:

| Arquivo | Backend | Construção |
| --- | --- | --- |
| `decl.c` | §5.1, §5.4 (regra 8), §5.16 | declarações; substituição local de nome; o `= {0}` implícito de `arena`; o parâmetro `type` apagado |
| `container.c` | §5.2 | struct de instância e seus verbos |
| `index.c` | §5.3 | `x[i]`, `x[i,j]`, e o `assert` sob `--checks` |
| `defer.c` | §5.5 | varredura de saídas e injeção do corpo |
| `match.c` | §5.6 | `tags` e o despacho |
| `loop.c` | §5.7 | `foreach` |
| `entry.c` | §5.8 | a unidade de ponto de entrada |
| `parallel.c` | §5.9 | o gestor, o `#pragma` e os dois lowerings |
| `result.c` | §5.12–5.14 | `else`, `at`, `outcome` e `corot` |
| `extent.c` | §5.15 | `extent`: struct de colunas e acesso por coluna |
| `check.c` | §5.17 | as verificações `debug` (`KEEL_CHECK`); o `assert` de índice continua em `index.c` |
| `binder.c` | §5.18 | o binder de dimensão |
| `protocol.c` | §5.19 | as instâncias de função sobre protocolo |

Três observações sobre o corte:

**As seções 5.10 e 5.11 do backend não têm arquivo.** `keel.routine` e o par cursor/partição são
funções de instância como outras quaisquer — quem as emite é `container.c`. Um
arquivo para elas seria um arquivo vazio com um comentário dizendo que não faz
nada, e a tabela acima já diz isso melhor.

**`result.c` agrupa três seções** porque `else`, `at` e os produtores de
`outcome`/`corot` são a mesma peça vista de três lados: `x = f() else …` testa
o `failed` que `at` produz e que `win`/`fail` escrevem. Separá-los daria três
arquivos que só se chamam entre si.

**A fronteira que interessa é a do `writer.c`.** Nenhum dos arquivos de
construção escreve texto direto no buffer: todos passam pelo `KWriter`, que é
o único que conhece os contadores de linha. É a decisão **[E4]**, e é ela que
dá sentido ao corte — cada arquivo de construção decide **o quê** emitir, e um
arquivo só decide **onde a linha cai**.

O acoplamento que sobra entre eles é pequeno e num sentido só: `emit.c` chama
os demais; os demais chamam `writer.c`, `mangle.c` e `layer.c`. Construção não
chama construção, com uma exceção inevitável — `defer.c` roda **depois** de
todas, sobre o corpo já emitido, porque precisa dos pontos de saída que as
outras criaram (backend §5.5.1, "`defer` é a última passagem de fluxo").

**Fotografia de 2026-11-02:** o corte vale, e os nomes divergiram. O que existia em
`engine/emit/` e a que item da tabela corresponde:

| Arquivo | O que a tabela previa |
| --- | --- |
| `emit.c` | só `k_em_node_edits`, o despachante das edições de um nó (desde 2026-11-02 o resto foi repartido, abaixo) |
| `lines.c` | a mecânica de linhas e edições: `copy_edited`, `emit_line`, `emit_split`, `split_line`, `comment_edits`, `drop_nested`, `emit_range` |
| `files.c` | a montagem dos arquivos: `type_h_body`, `h_body`, `emit_header`, `emit_entry`, `emit_c`, `k_emit_file` e a emissão do `.h`/`.c` de instância |
| `decls.c` | as declarações de nível de arquivo: visibilidade, `typedef`, `tags`, `extern` de variável, protótipo, `import_c`, `constexpr` de módulo sob C11 e o `extern_c` |
| `generic.c` | a partição de módulo genérico (backend §4.4.1): o que é do módulo e o que é da instância |
| `supported.c` | `k_em_supported()` e a verificação de ilhas: cada construção expõe hoje seu `k_em_handles_*`, chamado pelo despachante de suporte |
| `emit_core.c`, `writer.c`, `mangle.c` | a mecânica comum, o `KWriter`, o mangling; as camadas do `layer.c` ficaram em `files.c` |
| `uses.c`, `roles.c` | `decl.c`: substituição local de nome, os usos de outro módulo, os papéis |
| `instance.c` | o fecho e a emissão de instância, e também o `container.c` |
| `array.c`, `index.c`, `subscript.c` | `index.c`: o `array`, o índice verificado, o açúcar |
| `defer.c`, `match.c`, `parallel.c`, `extent.c` | os mesmos |
| `defer_scope.c` | análise compartilhada dos escopos do `defer`, separada depois deste inventário |
| `foreach.c` | `loop.c`, e também o `walk` |
| `else.c`, `rangelit.c` | `result.c` |
| `constexpr_block.c` | o `constexpr` de bloco sob C11 (backend §9.2), que a tabela não previa |
| `routine.c` | o `.state = {0}` do inicializador (backend §5.10 r2): a §5.10 ganhou arquivo, ao contrário da observação acima |
| `core.c` | os verbos do núcleo (`keel.length`, backend §5.3 r7) |
| `use_paths.c` | caminhos de nomes usados pelo emissor, separados de `uses.c` depois deste inventário |

Em 2026-12-03, `foreach.c` lê `KTraversal` de `KAst.traversals`, preenchido
na passagem das ilhas. O texto de detalhe da ilha continua servindo ao dump;
ele não é mais reanalisado para descobrir o tipo e o prefixo dos verbos da
travessia. Esta mudança preserva o texto emitido nos dois perfis.

Sem arquivo próprio: o `check.c` (as verificações de `debug` saem onde a
construção as pede), o `binder.c` (o binder de dimensão é do `array.c` e do
`uses.c`), o `protocol.c` (as instâncias de função sobre protocolo saem pelo
`roles.c` e pelo `stop_gen.c`) e o `entry.c` (a unidade de entrada é do
`files.c`).

---

## 3. A entrada

```c
typedef struct {
    KModuleDecl   *decl;        /* o que o .k declara, na ordem do fonte — forma em parser-design.md §2.3 */
    KSymbolTable  *syms;        /* símbolos locais e o fecho de imports   */
    KInstanceSet  *instances;   /* as instâncias que os usos pediram      */
    bool           compiled;    /* é o módulo da invocação?               */
    KProfile       profile;     /* c11 | c23                              */
    KEmitOptions   opts;        /* --checks, --line, --parallel-lowering  */
} KEmitInput;
```

**`decl` preserva a ordem do fonte.** Não é conveniência: a ordem de emissão é a
ordem de declaração (§6), e um emissor que reordenasse teria que justificar a
nova ordem e mantê-la estável.

**`instances` já vem fechado.** Quem o fecha é o parser, ao resolver os usos;
o emissor não descobre instância nova enquanto emite. A razão está na §7.

---

## 4. Os três arquivos

O emissor produz `.type.h`, `.h` e — só quando `compiled` — `.c`. O backend §4.1
dá a tabela de quem vai onde, e ela se lê como uma função de duas entradas:

```
posição(declaração) = f(visibilidade, camada)
```

| Escrita no `.k` | `.type.h` | `.h` | `.c` |
| --- | --- | --- | --- |
| tipo, `pub` ou `priv` | definição | — | — |
| `constexpr` de módulo | definição | — | — |
| `import_c` | `#include` | — | — |
| função `pub` | — | protótipo | corpo |
| função `pub inline` | — | protótipo, depois `static inline` + corpo | — |
| função `priv` | — | — | corpo, com `static` |
| variável `pub` | — | `extern T v;` | `T v = …;` |
| variável `priv` | — | — | definição, com `static` |
| `extern_c { … }` / `pub extern_c { … }` | — | conteúdo intacto | — |
| `extern_c [type_h] { … }` / `pub extern_c [type_h] { … }` | conteúdo intacto | — | — |
| `priv extern_c { … }` | — | — | conteúdo intacto |
| diretiva de topo | — | preservada | — |
| C de topo que não é diretiva nem construção keel (`static_assert`) | conteúdo intacto | — | — |

Três armadilhas que o backend nomeia e que o emissor tem que acertar na
primeira vez, porque as três compilam e só falham depois:

1. **Variável pública nunca sai `static` no `.h`.** Compila, linka, e dá uma
   cópia por unidade de tradução — um módulo escreve, outro lê zero, sem aviso.
2. **Tipo `priv` vai para o `.type.h`**, não para o `.c`. Privacidade é do keel;
   o arquivo não é o mecanismo.
3. **`import_c` vai para o `.type.h`**, a camada mais baixa, porque um tipo do
   módulo pode precisar do header (`pub struct Log { FILE *f; };`).

### 4.1 As quatro seções do `.h`

O `.h` tem quatro seções, nesta ordem (backend §4.3.2, regra 3), e o runner do
golden verifica a ordem sem compilar nada (invariantes I1 e I2):

```
1. #include do próprio .type.h, e do .type.h de todo tipo por valor
2. protótipos e declarações extern
3. #include do .h de cada módulo ou instância que os corpos chamam
4. corpos
```

**A seção 2 antes da 3 é o que permite recursão mútua** entre corpos do módulo,
e é por isso que `pub inline` leva protótipo *e* corpo, não só o corpo.

**A seção 3 depois da 2 é o que quebra o ciclo de chamada.** O ciclo de layout
já é acíclico pelo corte em dois; o de chamada fica inofensivo por esta ordem.

### 4.2 O cabeçalho e a guarda

Toda saída abre com uma linha (desenho do cgen §5.3) e fecha com a guarda
comentada:

```c
/* <caminho relativo a --dest-dir> — generated from <caminho do .k> by cgen, C23 profile. */
#ifndef <GUARDA>
#define <GUARDA>
…
#endif /* <GUARDA> */
```

A guarda é o caminho relativo em maiúsculas, com todo caractere fora de
`[A-Z0-9]` virando `_`. **[E1] O `#endif` leva sempre o comentário da guarda**,
em módulo e em instância — o golden tinha as duas formas, e um gerador só não
pode ter duas.

Não há data nem versão no cabeçalho: entraria no arquivo e quebraria o
determinismo.

**[E6] As linhas vazias de um header são fixas** (decisão do André,
2026-10-23). O golden as tinha de várias formas, e a saída byte a byte exige
uma só:

```c
/* … — generated from … */
#ifndef G
#define G
                      ← R0: sempre uma, depois da guarda
#include "…"          ← o bloco sintético do topo (R2: sem linha vazia dentro)
                      ← R1: uma, se houver bloco
…conteúdo…            ← R3: num .h, uma entre seções não vazias
                      ← R5: sempre uma, antes do #endif
#endif /* G */
```

- Linhas vazias sintéticas não se somam: num arquivo só com a guarda e o
  bloco, a R1 e a R5 são a mesma linha.
- A R3 separa as seções do §4.1: protótipos | includes da seção 3 | corpos.
- R6: entre duas declarações de header (tipo, declaração adiantada,
  `import_c`, protótipo, `extern`, `constexpr` de módulo, corpo `static
  inline`) não há linha vazia, nem quando o `.k` tem uma na lacuna: a
  seguinte leva o `#line` que o contador pedir (backend §6). Era a forma de
  quase todo o golden; os 22 headers que destoavam foram alinhados pelo
  `layout-check.py --fix`.
- R4: o `.c` e o `main_*.c` não levam linha vazia sintética. No `.c`, o
  `#line 1` vem logo depois dos includes (backend §6, regra 3).
- Fora disso, linha vazia só existe como linha do `.k` (backend §6).
- Linha vazia sintética é `k_emit_raw`: ela avança o contador, e, se a linha
  seguinte for mapeada, o `KWriter` decide o `#line` sozinho.

---

## 5. Nomes

O mangling é do backend §2.1 e se resolve por concatenação, sem tabela:

```
símbolo   = <nome canônico M.mod, com . → _ e o encurtamento do backend §2.1> [ _ <argumento canônico> ]* [ _<sufixo de aridade> ]
arquivo   = <componentes-pai do módulo>/<símbolo>.<ext>
guarda    = <caminho> em maiúsculas, não-alfanumérico → _
```

Ordem importa: **primeiro o tipo, depois a aridade** — `keel_slice_i32_ptr1`,
nunca `keel_slice_ptr1_i32`.

O sufixo de aridade só existe **quando o verbo é declarado em mais de uma
aridade** (backend §2.1). A forma que recebe só o contêiner não leva sufixo; as
demais levam o número de argumentos além dele. Verbo de aridade única não leva
sufixo, quantos argumentos tenha — `get(b,i)` é `_get`, não `_get1`.

**A grafia gerada nunca contém `__` nem começa por `_` seguido de maiúscula.**
Qualificador que começa por `_` perde o underscore e baixa a caixa: `_Atomic u32`
dá `_Atomic_u32` como argumento canônico, e `keel_buffer__Atomic_u32` teria `__`
no meio — então sai `keel_buffer_atomic_u32`.

Duas verificações são do emissor, porque só ele conhece o nome final:
`name-too-long` (teto de 215 desde a 0.4.0, sem opção para baixá-lo) e
`canonical-name-collision`.

---

## 6. A ordem de emissão

> **[E2] A ordem de emissão é a ordem de declaração no `.k`, em toda seção.**

Dentro de cada uma das quatro seções do `.h`, e dentro do `.type.h` e do `.c`,
as declarações saem na ordem em que o fonte as escreve. Uma instância emite os
verbos na ordem em que o genérico os declara.

Parece óbvio e não é: o golden tinha `keel_outcome_i32.h` emitindo `value`(24)
antes de `code`(23), e `keel_arena.h` em ordem alfabética. Ordenar por outro
critério — alfabética, por camada, por uso — é estável e determinístico, e
ainda assim errado: quem lê o gerado ao lado do fonte perde a correspondência, e
o `#line` de cada declaração passa a saltar para trás.

A exceção é a **seção 1 do `.h`**, cujos `#include` não vêm do fonte. Ali a
ordem é: o próprio `.type.h`, depois os demais **na ordem em que o primeiro uso
aparece no fonte**.

---

## 7. As instâncias

### 7.1 Quem instancia é quem usa

Uma instância é criada pelo **uso**, não pela declaração do tipo argumento
(backend §4.3). Dois módulos que usam `buffer i32` geram o mesmo header, byte a
byte, e a segunda escrita é no-op — é isso que torna a corrida sob `make -j`
inofensiva.

### 7.2 A instância sai inteira

> **O header de instância embutida é função apenas do próprio nome** (backend
> §7.2).

Disso decorre a regra que mais custa a implementar e que é a menos intuitiva:
**a instância emite todos os verbos do genérico**, e não os que o módulo que a
pediu chama. Recortar faria o arquivo ser função de quem o usa, e aí dois
módulos com usos diferentes escreveriam conteúdos diferentes no mesmo caminho,
em laço, retriggando compilação — exatamente o que o §7.1 existe para evitar.

### 7.3 O fecho transitivo

Emitir a instância inteira puxa as instâncias que os verbos dela mencionam:

```
slice i32   ──at──▶   outcome i32
            ──clone──▶ outcome slice i32
buffer i32  ──clone──▶ outcome buffer i32
            ──as_slice, partition──▶ slice i32
```

O fecho é calculado pelo parser, antes da emissão (§3), e converge: `outcome T`
não declara verbo que crie instância nova.

**O grafo de layout tem de ser acíclico** (backend §4.3.1). Campo por valor é
L1→L1; campo por ponteiro é L1→L0 e corta a aresta. `layout-cycle` é o
diagnóstico quando não corta.

### 7.4 Instanciação degenerada

Nem todo verbo do genérico sobrevive a todo argumento (spec §4.3). A decisão é por instância, calculada no parser antes da emissão.

| Argumento | Campos e verbos |
| --- | --- |
| `void` | `T value` é omitido; `T *ptr` permanece como `void *ptr`. Leitores/escritores do valor omitido e assinaturas que exigem objeto `void` por valor ficam indisponíveis. |
| `const T` | O campo conserva o qualificador. Escritas explícitas no valor constante tornam o verbo indisponível; alterar um ponteiro para esse valor não é escrever no valor. |

O parser reconhece atribuição simples/composta e incremento/decremento sobre campos conhecidos e seus acessos explícitos. Não deduz efeitos de `memcpy` ou de outras funções C opacas, nem segue cópias de ponteiros. A existência de lvalue em posição de leitura não torna um verbo indisponível.

**A propagação é transitiva:** uma chamada conhecida a verbo indisponível torna o chamador indisponível naquela instância. Por exemplo:

```plain
set          escreve ptr[i] constante: indisponível
fill         chama set: indisponível
reset_values chama fill: indisponível
```

Também `slice.at` fica indisponível quando sua chamada conhecida a `outcome.win1` escreve o campo constante de `outcome const char`. Uma chamada C opaca como `memcpy` não é uma causa reconhecida automaticamente; a lista histórica de omissões do golden deve ser confrontada com esse contrato, não usada para introduzir análise de efeitos C.

A propagação é monotônica sobre o conjunto finito de verbos da instância: cada verbo passa de disponível a indisponível no máximo uma vez. **O grafo de chamadas pode ter ciclos.** Recursão sem causa proibida não invalida nada; recursão que alcança uma causa proibida recebe a marca. A exigência de aciclicidade do grafo de layout (§7.3) é outra propriedade.

**[E3] A superfície é função pura de (genérico, argumentos), calculada pelo parser e entregue ao emissor.** O parser retém causa, posição da operação e cadeia de chamadas. Não se recalcula a superfície durante a escrita do C.

O emissor suprime os corpos indisponíveis. Uma chamada reconhecida que permaneceria no programa emitido recebe `verb-not-in-instance` na posição da chamada. Importar o módulo sem usar esses verbos é permitido. Não se gera `static_assert(false)` no corpo: a asserção falharia ao traduzir a definição, mesmo sem chamada (backend §5.2.1).

**Qualificador de topo não sobrevive à cópia:** `get` sobre `slice const char` devolve `char`, não `const char`. A regra não remove a qualificação do armazenamento apontado.

---

## 8. O mapeamento de linhas

A invariante do backend §6 é mecânica e dispensa lista de casos:

> Dois contadores — a linha do `.k` em tradução e a linha da saída. **Sempre que
> divergem, emite-se `#line`.** Enquanto andam juntos, nada é necessário.

A implementação natural é um escritor que conhece os dois contadores:

```c
typedef struct {
    keel_buffer_char out;
    size_t           out_line;     /* linha corrente da saída        */
    size_t           src_line;     /* linha do .k que estamos emitindo */
    keel_slice_char  src_path;     /* caminho normalizado, com .k     */
    bool             line_enabled; /* --line=off desliga tudo         */
} KWriter;

void k_emit_at(KWriter *w, size_t src_line, keel_slice_char text);
```

`k_emit_at` compara, emite `#line` se preciso, escreve o texto e atualiza os
dois contadores. **Nenhum outro ponto do emissor escreve `#line`** — é o que
impede o mapeamento de se perder por um caso esquecido.

Quatro consequências que o emissor tem que honrar:

1. **Texto copiado nunca é reindentado.** Reformatar destrói a coluna de todo
   diagnóstico do compilador C naquela região.
2. **Em corpo de função, uma linha de fonte ocupa uma linha de saída.** Uma
   chamada de builtin longa sai numa linha só. É a única concessão deliberada ao
   princípio 2, e ela se paga: é o que faz o erro do C cair na linha certa.
3. **O `.c` preserva a estrutura de linhas do fonte.** O que foi para header
   deixa linha vazia. Um `#line 1` abre, e daí em diante só as expansões de
   várias linhas ressincronizam.
4. **Comentários viram espaços da mesma largura**, com as quebras preservadas e
   o espaço sobrando no fim da linha cortado.

**Declaração sintetizada não leva `#line`**: a declaração adiantada de um campo
por ponteiro, o `#include` do próprio `.type.h`. Falha ali é bug de ferramenta,
não erro do usuário, e apontar para o `.k` mentiria. Os `#include` sintéticos
de perfil (`<stdbool.h>`, `<assert.h>` sob C11) vêm antes do primeiro
`#line`, para não herdarem a linha de um `import_c`.

**Ao pé da letra (decisão do André, 2026-10-22).** O golden segue a invariante
e mais nada: um `#line` sai quando, e só quando, os contadores divergem. A
regra antiga de "um `#line` antes de cada declaração de header" pôs 703
diretivas redundantes no golden (44,6% do total), e elas saíram. A auditoria
(`tools/agents/reports/T1-line-audit.md`) mapeou de onde vêm as divergências
reais, que são o que o `KWriter` tem de produzir:

| Divergência | Exemplo |
| --- | --- |
| linhas do `.k` que não saem (em branco, comentário, `module`, o que foi para outro arquivo) | a declaração seguinte de um header, depois de um corpo que foi para o `.c` |
| a saída reordena o `.k` | uma instância emite os verbos do genérico; o lowering de `parallel`/`match` |
| uma linha do `.k` vira várias | struct de instância: ressincroniza depois |
| uma linha injetada no meio de um corpo | o `KEEL_CHECK` do `as_slice` (backend §5.17, 7a): `#line` logo depois dele |

Com `k_emit_at`, todas são o mesmo caso: a linha pedida não é a que o contador
da saída daria.

### 8.1 A nota de instanciação

`#line` leva o erro dentro de uma instância ao fonte do genérico — certo, mas não
diz **qual** instanciação quebrou. A instância carrega a posição do primeiro uso
que a criou, e o cgen acrescenta:

```plain
coll.k:14:12: error: invalid operands to binary + […]
sim.k:7:1: note: in the instantiation of coll.stack at geom.Point
```

Esse `note:` é do cgen. É a única informação que o mapeamento sozinho não
alcança, e ele exige que a instância guarde a posição de criação.

---

## 9. Determinismo: onde ele escapa

O backend §7.1 exige saída byte a byte idêntica em qualquer máquina. As fontes
de variação, e o que fazer com cada uma:

| Fonte | Remédio |
| --- | --- |
| Iteração sobre hash table | ordenar por chave antes de emitir, ou não iterar — usar a lista ordenada do fonte (§6) |
| Ordem de descoberta de instância | o fecho é ordenado pelo símbolo canônico |
| Caminho absoluto no `#line` | a string é o caminho **normalizado do módulo**, com `.k`, nunca o do sistema de arquivos |
| Data, versão, hostname | não entram em arquivo gerado, em hipótese alguma |
| Ordem de `readdir` nas raízes de `-I` | a resolução de módulo é pela ordem dos `-I`, não pela do diretório |
| `%p`, endereço, contador global | não aparecem em nome gerado |

**O teste é barato e deve existir desde o primeiro dia:** gerar duas vezes na
mesma árvore e comparar byte a byte; gerar com as raízes em ordem embaralhada e
comparar.

---

## 10. O que cada construção pede do emissor

A tradução de cada construção é do backend §5. A tabela abaixo diz o que cada
uma exige da mecânica deste documento, que é o que a implementação precisa ter
pronto antes de atacá-las:

| Construção | Backend | Precisa de |
| --- | --- | --- |
| declaração com modificador | §5.1 | mangling; troca local de nome, sem gramática de declarador C |
| contêiner (struct + verbos) | §5.2 | instância inteira (§7.2), fecho (§7.3), camadas |
| açúcar `x[i]`, `x[i,j]` | §5.3 | despacho por aridade; `assert` sob `--checks` |
| `arena` | §5.4 | só o `= {0}` implícito na definição sem inicializador (ilha `implicit-init`); o resto é código comum da base |
| `defer` | §5.5 | varredura dos pontos de saída do escopo; injeção em cada um, ordem inversa |
| `tags` e `match` | §5.6 | `switch` com exaustividade já verificada; `tag-out-of-range` sob `--checks` |
| `foreach` | §5.7 | temporários de contêiner e comprimento, em bloco próprio |
| ponto de entrada | §5.8 | unidade separada, só sob `--main` |
| `parallel` | §5.9 | símbolo de controle fora do bloco; `#pragma` com cláusulas em ordem fixada |
| `keel.routine` | §5.10 | nada de especial: são funções de instância |
| cursor e partição | §5.11 | nada de especial: são verbos |
| `else` | §5.12 | declaração mais `if`, numa linha — sem `#line` |
| `at` | §5.13 | chamada de instância; o `if` é semântica, não verificação |
| `outcome`, `corot` | §5.14 | instância comum; `outcome void` é degenerada (§7.4) |
| `extent` | §5.15 | struct de colunas; acesso verificado sob `--checks` |
| parâmetro `type` | §5.16 | pares `size_t` na assinatura; `sizeof`/`alignof` e o cast no ponto de chamada |
| verificações `debug` | §5.17 | `KEEL_CHECK` injetado, e o `#line` logo depois dele (§8) |
| binder de dimensão | §5.18 | o parâmetro de dimensão na assinatura e na chamada |
| função sobre protocolo | §5.19 | uma instância por combinação de tipos concretos, sem vtable |

**Ordem de implementação sugerida**, que é a ordem em que o golden deixa de
falhar por mais casos, todas do backend §5: 5.1 → 5.2 → 5.3 → 5.5 → 5.7 → 5.12
→ o resto.
`defer` (backend §5.5) vem cedo de propósito: é a construção que mais mexe na estrutura
do corpo, e descobrir tarde que o escritor de linhas não a suporta custa caro.

---

## 11. Decisões deste documento

| | Decisão | Por quê |
| --- | --- | --- |
| E1 | `#endif` leva sempre o comentário da guarda | o golden tinha as duas formas; um gerador só não pode ter duas, e a comentada é a que ajuda em header longo |
| E2 | A ordem de emissão é a ordem de declaração, em toda seção | qualquer outra ordem é estável e ainda assim quebra a correspondência com o fonte que o `#line` promete |
| E3 | A superfície de uma instância é função pura de (genérico, argumentos), calculada pelo parser e entregue ao emissor | o `verb-not-in-instance` é do parser e precisa dela; calcular duas vezes, com dois códigos, é onde a divergência nasce |
| E4 | Todo `#line` sai por um único ponto do código, o `KWriter` | a invariante do §6 do backend é fácil de enunciar e fácil de furar; concentrá-la num lugar é o que a torna verificável |
| E5 | Um `.c` por funcionalidade em `engine/emit/`, mais cinco de mecânica comum | um `emit.c` único seria o maior arquivo do projeto e o que mais muda; o corte por construção faz cada mudança do backend §5.x cair num arquivo só |
| E6 | As linhas vazias de um header são fixas: depois da guarda, depois do bloco sintético, entre seções do `.h` e antes do `#endif`; nenhuma entre declarações (R6) nem no `.c` | a saída é byte a byte, e o golden tinha as duas formas em cada ponto |

---

## 12. Testes

**Estado atual:** `test/cgen/gen_golden.sh` compara a saída do cgen com os
esperados C11/C23 escritos à mão; `golden/run.sh` compila e executa os casos.
`test/run.sh` reúne os dois oráculos e a documentação. A lista abaixo registra
o que faltava durante a implementação inicial, não uma fila de testes aberta.

O golden já é a suíte deste documento, e o runner já verifica o que dá para
verificar sem compilador: o corte em duas camadas (I1), a ordem das seções do
`.h` (I2), a existência do `.c` por módulo compilado e sua ausência em genérico.

O que se previa acrescentar quando o emissor ainda não existia (os itens 1 e
3 já são cobertos pelos testes atuais):

1. **Comparação byte a byte** do gerado contra `expected/` — hoje o runner
   compila o `expected/`, não o compara com nada, porque não há o que comparar.
2. **Determinismo**: gerar duas vezes, comparar; embaralhar a ordem das raízes,
   comparar.
3. **O caso do `#line`**: o 016 já afirma posições sem escrever número nenhum,
   lendo os marcadores `/* ERROR */` do próprio fonte. É o molde para os demais.
   Para o golden inteiro, o runner já roda `golden/line-check.py --check`
   (desde 2026-10-22): nenhum `#line` redundante, e nenhuma linha fora do
   lugar além das revisadas em `golden/line-check.allow`. A comparação byte a
   byte do item 1 herda isso sem custo.

---

## 13. Pendências

| | Onde | Divergência |
| --- | --- | --- |
| C1 | backend §5.9 × golden | a ordem das cláusulas do `#pragma` está fixada no §10.6 do backend, mas nenhum caso exercita captura de dois escalares ou de dois `byref` — a ordem dentro de cada cláusula não está sob teste |
| C2 | este documento × golden | o fecho histórico de 7 arquivos foi calculado à mão; revisar os esperados sob o contrato de escritas explícitas e preservação de `void *`, depois comparar com o fecho calculado pelo parser. Chamadas C opacas não justificam omissão automática. **Comparado em 2026-10-02** (parser, etapa 4i): o fecho calculado coincide com os headers de instância do golden em todos os casos com oráculo de dump. A superfície divergia num ponto: `keel_slice_const_char.h` omitia `clone`, cuja única escrita é o `memcpy`, e pelo contrato o verbo fica. Escrito como estava, o corpo não compilava (`memcpy` sobre `const char *` viola restrição do C), e a base passou a copiar por `memcpy((void *)data, …)`, já que a memória da arena nunca é constante. O esperado ganhou `clone` nos dois perfis. **Resolvida.** |
