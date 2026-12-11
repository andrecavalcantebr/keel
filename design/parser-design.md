<!--
   FILE: parser-design.md
   DESC: desenho do reconhecimento e da tabela de símbolos
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Sep, 2026
   LICENSE: CC BY-SA 4.0
-->

# parser — desenho do reconhecimento e da tabela de símbolos

**Estado em 2026-12-03:** o parser já produz as declarações, ilhas, diagnósticos
e o fecho de instâncias usados pelo cgen. Os estados de 2026-09/10, a
dependência “a decidir” na §3.2 e os marcos M2/M3 da §10 são registros da
implementação inicial. A divisão atual está em `tools/cgen/src/engine/parser/`;
o [mapa de `design/`](README.md) aponta para os testes e demais camadas.

> © 2026 Faculdade de Engenharia Elétrica e de Computação, Universidade
> Federal do Amazonas (FEEC/UFAM). Licenciado sob
> [CC BY-SA 4.0](../LICENSE-DOCS.md) ([tradução](../LICENSE-DOCS.pt.md)) —
> plano de implementação, não contrato normativo; o `cgen` e a Base keel têm
> licença própria, ver [`LICENSE.md`](../LICENSE.md). Escrita e revisão
> tiveram auxílio de Claude Opus (Anthropic), sob direção humana.

**Documento de implementação.** Cobre `engine/parser/parser.c` e `engine/symtab.c` da
[`cgen-tool.md`](cgen-tool.md) §3.1 — o que fica entre o lexer
([`lexer-design.md`](lexer-design.md)) e a emissão
([`codegen-design.md`](codegen-design.md)). O contrato é
[`keel-spec.md`](../keel-spec.md) §§2 e 4. Este documento não acrescenta regra:
fixa a estrutura de dados, a ordem das passagens e onde cada verificação da
linguagem cai.

Onde **decide** algo que os normativos deixam aberto, a decisão vem marcada
**[P*n*]** e listada na §9.

---

## 1. O problema, numa frase

> Achar as ilhas sem entender o mar.

O parser percorre tokens procurando **posições** onde uma palavra contextual
tem função keel, e **símbolos** que ele mesmo registrou. Tudo o mais é região
opaca: atravessada com balanceamento de delimitadores, sem interpretação, e
copiada para a saída.

Duas consequências governam o desenho inteiro:

**Não há árvore de sintaxe do C.** O que o parser produz é uma lista de
declarações reconhecidas, cada uma com as fatias de texto opaco que a
acompanham. Uma função vira `{ assinatura reconhecida, corpo opaco }`, e o
corpo é revisitado depois para achar as ilhas de dentro.

**O reconhecimento depende do que já foi registrado.** `buffer i32 x;` só é uma
declaração keel porque `buffer` está na tabela como modificador de aridade 1.
Antes do import que o traz, a mesma linha é C opaco. É por isso que a coleta
vem antes da resolução (§3).

---

## 2. As estruturas

```c
typedef struct {
    KParser          lex;        /* lexer + lookahead (lexer-design §7)  */
    keel_arena      *arena;      /* tudo vive aqui; nada é liberado por nó */
    KSymbolTable    *syms;
    KDiagnosticSink *diag;
    KLoader         *loader;     /* a volta para tool.c, em import       */
    keel_buffer_Open opens;      /* pilha de delimitadores               */
} KParserCtx;
```

**[P1] Tudo é arena, nada é liberado por nó.** A memória do parser vem da `keel_arena` fornecida pela ferramenta por invocação, conforme cgen §3.2. Fontes, tokens, AST e tabelas permanecem válidos enquanto houver referências; a memória é liberada conjuntamente ao fim da invocação. O motor não faz E/S nem adquire memória do sistema por conta própria.

**Estado da implementação (2026-09-28):** a ferramenta fornece uma arena por invocação, apoiada em um único bloco obtido com `malloc`. Fontes, tokens, nós, símbolos, instâncias, strings e dumps usam essa arena; o bloco é liberado após os diagnósticos e a saída. Tokens, nós e instâncias da AST usam buffers gerados da base, assim como a tabela de símbolos, com as mesmas capacidades anteriores e acessos pelos verbos concretos. Arrays embutidos permanecem como antes. A capacidade inicial é configurável na compilação por `CGEN_ARENA_CAPACITY` (64 MiB por padrão, valor inicial ainda sujeito a medições).

Por ora, os vetores internos pequenos permanecem. Seus limites devem ser centralizados em constantes de compilação configuráveis (`constexpr` quando o perfil do código de implementação o admitir), usadas tanto para dimensionar o armazenamento quanto para verificar capacidade. Não se aumenta apenas a checagem conservando um vetor menor. A configuração inicial pode manter os valores atuais, a ajustar com programas reais.

Atingir um limite produz diagnóstico explícito, por exemplo: `profundidade de modificadores: solicitada 9, limite configurado 8; ajuste <constante>`. O identificador é `implementation-limit`; a mensagem nomeia a capacidade, o valor configurado, a demanda quando conhecida e a configuração a ajustar. Não é erro de sintaxe, nem autorização para truncamento silencioso. Esta seção documenta a política; a centralização de todos os limites existentes ainda precisa ser implementada.

**Evolução futura dos vetores:** os vetores internos pequenos podem posteriormente ser substituídos por buffers com ponteiro, comprimento e capacidade, com dados na arena já exigida pela arquitetura. Blocos maiores (por exemplo, 1 MiB, 2 MiB ou mais) e capacidades maiores serão avaliados com uso real. Essa mudança de representação não condiciona a adoção de arenas. Reset só ocorre quando nenhuma AST, tabela, diagnóstico ou fatia de fonte ainda referencia a região.

**Toda posição é uma fatia do fonte**, não uma cópia. `keel_slice_char` sobre o
buffer do arquivo, que vive enquanto o módulo estiver carregado. Linha e coluna
são calculadas sob demanda, contando quebras até o ponteiro — só o diagnóstico
precisa delas, e diagnóstico é raro.

### 2.1 A tabela de símbolos

```c
typedef enum {
    K_SYM_TYPE,        /* typedef, struct/union/enum nomeado, tipo de módulo */
    K_SYM_MODIFIER,    /* aridade e espécie de cada parâmetro                */
    K_SYM_FUNCTION,    /* retorno declarado e aridades                       */
    K_SYM_VARIABLE,
    K_SYM_CONSTANT,    /* constexpr, constante de enum                       */
    K_SYM_TAGS,        /* conjunto fechado e seus valores                    */
    K_SYM_MODULE,      /* alias ativo de import                              */
    K_SYM_EXTERN_C,    /* nome de extern_c: só a distinção variável/função   */
    K_SYM_PROTOCOL     /* contrato nomeado (spec §5.1); não emite C           */
} KSymKind;
```

O que cada espécie guarda é exatamente o que a spec §2.3 autoriza consultar — e
**nada além**. Em particular, `K_SYM_EXTERN_C` guarda a distinção entre
variável e função e mais nada: não há tipo ali, porque a linguagem não permite
conhecê-lo.

A busca é por grafia, num mapa por nome. **[P2] O mapa é ordenado e a iteração
é por ordem de inserção**, nunca por hash — a ordem de emissão é a ordem de
declaração (codegen §6), e uma tabela que só soubesse responder "existe?"
obrigaria a guardar a ordem duas vezes.

### 2.2 O escopo

Escopo léxico com encadeamento simples: cada bloco empilha, cada `}` desempilha.
O nível de arquivo é a raiz, e abaixo dela ficam os símbolos importados —
separados, porque `shadowed-injected-name` precisa distinguir "declarou por
cima de um nome injetado" de "redeclarou o próprio".

### 2.3 A árvore

**[P6] Não há árvore de sintaxe de C** (§1) — o que existe é uma lista
ordenada de declarações reconhecidas, cada uma com as fatias de C opaco que a
acompanham, mais uma lista ordenada de ilhas por corpo de função. É essa
estrutura que dá tipo ao `KModuleDecl *decl` que o codegen já assume
([`codegen-design.md`](codegen-design.md) §3), e aos campos que o despejo de
`--stop-after=parse` imprime ([`cgen-tool.md`](cgen-tool.md) §5.2) — o despejo
é uma projeção desta árvore, não um mecanismo à parte.

```c
/* Uma declaração de topo, na ordem do fonte — decl-module + top-item da
 * spec §2.2. Índice em KModuleDecl.decls. */
typedef enum {
    K_TOP_IMPORT, K_TOP_IMPORT_C, K_TOP_EXTERN_C,
    K_TOP_MODIFIER, K_TOP_INSTANCE, K_TOP_TAGS, K_TOP_EXTENT, K_TOP_PROTOCOL,
    K_TOP_TYPEDEF, K_TOP_STRUCT, K_TOP_FUNCTION, K_TOP_KEEL_DECL,
    K_TOP_OPAQUE               /* C que o passo 6 da §4 não classificou */
} KTopKind;

typedef enum { K_VIS_DEFAULT, K_VIS_PUB, K_VIS_PRIV } KVisibility;

typedef struct KTopDecl KTopDecl;
struct KTopDecl {
    KTopKind     kind;
    KVisibility  vis;
    bool         is_inline;          /* só K_TOP_FUNCTION */
    keel_slice_char name;            /* nome keel; vazio em K_TOP_OPAQUE */
    keel_slice_char pos;             /* token que ancora o diagnóstico (§5.2) */
    union {
        struct { keel_slice_char alias, module_path; bool types; } import_;
        struct { keel_slice_char header; } import_c;
        struct { bool type_h; keel_slice_char body; } extern_c;
        struct { bool byref; keel_buffer_KToken body; } modifier;   /* retém tokens (§5) */
        KKnownType instance;                          /* known-type já resolvido */
        struct { KTagItem *items; size_t count; } tags;
        struct { KExtentDim *dims; size_t dim_count;
                 KExtentField *fields; size_t field_count; } extent;
        struct { keel_slice_char name; } protocol;   /* decl-protocol, spec §5.1 */
        struct { keel_slice_char underlying; } typedef_;          /* spelling C, opaco */
        struct { KField *fields; size_t count; } struct_;
        KFunctionDecl function;
        struct { keel_slice_char declarator, init; keel_slice_char else_tail; } keel_decl;
        struct { keel_slice_char span; } opaque;
    } as;
};

/* decl-function da spec §2.2. body_opaque é a fatia entre '{' e '}' (passo 2,
 * "coleta"); islands só existe depois da passagem 3, "resolução" (§3). */
typedef struct {
    keel_slice_char return_type;    /* spelling, opaco: o backend não interpreta */
    KParam         *params;
    size_t          param_count;
    bool            has_body;
    keel_slice_char body_opaque;
    KIsland        *islands;
    size_t          island_count;
} KFunctionDecl;

/* Uma ilha dentro de um corpo — a unidade que --stop-after=parse imprime
 * (cgen-tool.md §5.2). O detalhe de cada espécie é o que a tabela do §5.2 já
 * fixa; a struct só nomeia os campos em vez de compor a string na hora. */
typedef enum {
    K_ISLAND_TYPE, K_ISLAND_NAME, K_ISLAND_CALL,
    K_ISLAND_REF, K_ISLAND_DEFER, K_ISLAND_IMPLICIT_INIT,
    K_ISLAND_FOREACH, K_ISLAND_MATCH, K_ISLAND_INDEX,
    K_ISLAND_RANGE_INDEX, K_ISLAND_ARRAY, K_ISLAND_ARRAY_INDEX
} KIslandKind;

typedef struct {
    KIslandKind kind;
    keel_slice_char pos;             /* âncora da espécie, ver tabela §5.2 */
    union { /* um membro por espécie, campos = colunas do §5.2 */
        struct { KKnownType written; keel_slice_char c_symbol; } type_;
        struct { keel_slice_char name, symbol; } name_;
        struct { keel_slice_char callee, symbol; int arity;
                 KAdaptMark *marks; size_t mark_count; } call_;
        /* … ref, defer, implicit_init,
             foreach, match, index_, range_index_, array_, array_index_ */
    } as;
} KIsland;

/* Uma instância pedida — modificador + argumentos, fechada pelo parser
 * (§5). Uma por identidade canônica; ordem = primeiro uso. */
typedef struct {
    KKnownType      shape;           /* modificador + argumentos, canônico */
    keel_slice_char symbol;          /* produzido por mangle.c — ver §10 */
    keel_slice_char first_use;       /* posição, para a nota de instanciação (backend §6.1) */
} KInstanceUse;

/* A raiz: o que um .k inteiro produz para o emissor. */
typedef struct {
    keel_slice_char module_name, pos;
    KTopDecl       *decls;           /* ordem do fonte — codegen §3 exige isso */
    size_t          decl_count;
    KInstanceUse   *instances;       /* fecho completo, ordem de primeiro uso */
    size_t          instance_count;
} KModuleDecl;
```

`KKnownType`, `KParam`, `KField`, `KTagItem`, `KExtentDim`/`KExtentField` e
`KAdaptMark` são os tipos auxiliares menores — a forma de `known-type` da
gramática, um parâmetro, um campo de struct, um item de `tags`, uma
dimensão/coluna de `extent`, uma marca `&k`/`type:k` do §5.2. Ficam à parte,
não embutidos no corpo de `KTopDecl`, porque cada um é reusado em mais de um
lugar: `KParam` em função e em `modifier`; `KKnownType` em `specifier`, em
`K_TOP_INSTANCE` e em `KInstanceUse.shape`.

**`body_opaque` e `islands` coexistem de propósito.** A passagem 2 preenche só
`body_opaque`; a passagem 3 preenche `islands` a partir dele. É o que permite
que a etapa `decl` do despejo (§3.2) funcione antes de a etapa `ilha` existir
— o campo já está lá, só vazio.

**`modifier.body` é `buffer KToken`, não `keel_slice_char`**, pela mesma razão
da §5: um módulo genérico retém o fluxo de tokens depois de processado, porque
o corpo é revisitado por cada instância que o fecho descobre — sobreviver como
fatia de texto não bastaria.

**Nenhum campo novo em `KSymbolTable`.** A árvore referencia símbolos por
grafia (`keel_slice_char name`) e a tabela resolve; não duplica o que a §2.1
já guarda.

---

## 3. As passagens

> **[P3] Três passagens sobre o mesmo buffer de tokens, não uma.**

Uma passagem só não serve: `pub i32 f(void) { … }` pode chamar `g`, declarada
depois, e `buffer i32 x;` precisa que `buffer` já esteja na tabela. A
alternativa — resolver por adiamento, com lista de pendências — dá o mesmo
resultado com mais estado.

| | Passagem | O que faz | O que ainda não faz |
| --- | --- | --- | --- |
| 1 | **cabeçalho** | `module`, `import`, `import_c`, `extern_c`; carrega o fecho | não olha declaração |
| 2 | **coleta** | registra tipos, modificadores, funções, variáveis, constantes, tags do arquivo | não entra em corpo de função |
| 3 | **resolução** | percorre corpos e inicializadores; reconhece construções, usos e verbos | — |

A passagem 1 é a única que chama de volta a ferramenta. Ela termina com o fecho
de imports resolvido, e é nela que `circular-import` aparece — a pilha de carga
vive em `tool.c`, e o parser só reporta na posição do `import`.

A passagem 2 não entra em corpo porque o corpo pode usar o que vem depois dele.
Ela atravessa `{ … }` como região balanceada e guarda a fatia.

A passagem 3 é a única que pode criar instância, e é onde o fecho (§5) cresce.

### 3.2 Etapas de construção, com saída

As três passagens acima não precisam nascer completas para dar sinal de vida.
O despejo `--stop-after=parse` já distingue quatro níveis cumulativos
([`cgen-tool.md`](cgen-tool.md) §5.2), e o oráculo
(`test/cgen/parse_dump.sh`) já compara por `diff -u` em cada um —
**cada etapa abaixo é aditiva**: uma vez acesa, faz aparecer linhas novas sem
quebrar as anteriores.

| Etapa | Nível do despejo | Cobre (spec §2.2) | Passa a existir | Oráculo |
| --- | --- | --- | --- | --- |
| 1 | `header` | `unit`, `decl-module`, `import`, `import-c`, `extern-c` (casca, corpo `<opaque>`) | `KModuleDecl` com nome e imports; `paths.c`/`tool.c`/`KLoader` mínimos | `parse_dump.sh header` |
| 2 | `decl` | `top-decl` completo, corpo de função e de `struct`/`modifier` ainda `<opaque>` (passagem 2) | `KTopDecl` por declaração; `KSymbolTable` populada | `parse_dump.sh decl` |
| 3 | `inst` | aplicação direta de modificador em `specifier`, sem entrar em corpo | `KInstanceUse` das instâncias escritas literalmente | `parse_dump.sh inst` |
| 4a | `ilha` (parcial) | `decl-keel`, `container`, `call` | primeiras `KIsland` de espécie `type`, `name`, `call`, `ref` | golden 001 |
| 4b | `ilha` | `decl-array`, `index`/`range-index` | espécies `array`, `array-index`, `index`, `range-index` | golden 002, 003, 006, 015, 025 |
| 4c | `ilha` | `defer` | espécie `defer` | golden 001, 005, 014, 017 |
| 4d | `ilha` | `foreach`, `walk` | espécie `foreach` (e o que `walk` precisar) | golden 001, 019 |
| 4e | `ilha` | `parallel`, `worker-exit` | manager e `win`/`fail` | golden 004, 012 |
| 4f | `ilha` | `match`, `tags-block` | espécie `match` | golden 009 |
| 4g | `ilha` | `assign-else`, `else-tail` | tratamento de resultado (via `call` com marca) | golden 011, 018, 021 |
| 4h | `ilha` | `decl-extent`, `extent-column` | espécie(s) de coluna de `extent` | golden 020 |
| 4i | `ilha` (fecho) | resolução completa de instância por fecho de genérico (§5) | `KInstanceUse` fechado, não só direto | golden 007, base inteira |

**Estado em 2026-10-03:** as etapas 1, 2, 3 e 4a–4i estão acesas, com oráculo
de dump e casos de falha (`tools/cgen/src/engine/README.md`). As espécies novas
da 4e, da 4g e da 4h são `parallel`, `worker-exit`, `else`, `extent` e
`column`; a 4i acrescenta as linhas `closure` e `unavailable`
([`cgen-tool.md`](cgen-tool.md) §5.2), e o fecho fica como dado em
`KAst.closure`. Os diagnósticos do §7 estão todos emitidos, inclusive a análise
de papéis (spec §4.12), salvo `dim-generates-declaration`, que esperava
definição e saiu do catálogo em 2026-11-07 (rationale, "Por que não há
`dim-generates-declaration`"); os delimitadores são pareados por
alternativa de `#if` numa passagem própria (`parser_delimiters.c`), na
carga, antes do parse.

4a–4i seguem a ordem dos casos golden, no espírito do M6 do
[`cgen-tool.md`](cgen-tool.md) §9 ("uma construção por vez, na ordem dos casos
golden") — esta tabela só nomeia essa ordem por espécie de ilha.

**Dependência histórica, resolvida na implementação:** a etapa 3 (`inst`) já precisa do
**símbolo C** de cada instância (`inst <modificador> <argumentos> <símbolo>
<pos>`), que é produzido pela função de nomeação canônica que
[`codegen-design.md`](codegen-design.md) §2 atribui a `mangle.c`. Isso empurra
`mangle.c` — só a função de nomeação, não `writer.c` — para antes do fim do
M2, e não a partir do M3 como a tabela original de marcos sugeria (§10).
O parser atual usa `engine/names.c` para a nomeação, e as ilhas de travessia
guardam em `KAst.traversals` o tipo e os símbolos resolvidos para o emissor.

### 3.3 Recuperação de erro

**[P4] O parser não tenta reparar; ele ressincroniza e continua.** Diante de um
diagnóstico de `error`, abandona a construção corrente e avança até o próximo
ponto seguro — `;` no nível externo, `}` que fecha o escopo corrente, ou
início de declaração de topo. Continuar é o que permite relatar vários erros na
mesma invocação, que é o que um build espera.

Nada é escrito quando houve `error` (desenho do cgen §3.3, passo 8), então a
recuperação não precisa produzir árvore correta — só precisa não travar nem
inventar símbolo.

---

## 4. Reconhecer uma declaração

É o ponto mais delicado do parser, porque é onde C e keel se parecem mais. A
spec §2.3 dá a tabela das condições; a implementação natural é um teste em
ordem, sobre a lookahead, no início de cada declaração:

```plain
1. palavra do núcleo em posição de topo?        → construção keel
2. IDENT registrado como modificador?           → consome a aridade declarada,
                                                  recursivamente, e segue para
                                                  o declarador
3. IDENT registrado como tipo?                  → declarador
4. 'array' | 'constexpr'?                       → forma própria
5. casa a regra de função da spec §2.3?         → assinatura reconhecida,
                                                  corpo opaco
6. senão                                        → região opaca até o ';' externo
```

**O passo 5 é o que mais erra.** A regra da spec não é "tem parênteses": o
grupo final de parâmetros não pode ser precedido de `=` externo, e o `(` tem
que ser imediatamente precedido do `IDENT` do nome. `int (*f)(void);` falha
porque o token anterior ao grupo é `)`; `int x = f(1);` falha pelo `=`. As duas
continuam C opaco, e **isso não classifica o tipo delas** — o parser não
aprendeu nada sobre `f` ou `x`.

**O passo 2 consome por aridade, não por gramática.** `buffer slice char lines`
é `buffer` aplicado a `slice char`, e o parser sabe disso porque `buffer` tem
aridade 1 e `slice` tem aridade 1. Sem os símbolos, a mesma sequência é três
identificadores.

### 4.1 A ressalva de `symbol-redeclaration`

Os padrões `IDENT IDENT` e `IDENT '*' IDENT` em início de statement, com o
segundo identificador sendo símbolo keel conhecido, são recusados **sem tentar
resolver o primeiro como tipo C**. É a spec §2.5, e a implementação é literal:
dois tokens de lookahead e uma consulta. O parser não precisa saber se o
primeiro é um tipo.

---

## 5. As instâncias

O parser é quem descobre instância, e quem **fecha** o conjunto antes de
entregar ao emissor (codegen §3). A estrutura é `KInstanceUse` (§2.3); esta
seção descreve como o conjunto se fecha, não a forma do dado.

```plain
uso reconhecido  →  identidade canônica  →  já na tabela?  →  não: registra,
                                                                e fecha sobre
                                                                os verbos do
                                                                genérico
```

**O fecho exige o corpo do genérico.** `slice i32` puxa `outcome i32` porque
`at` devolve `outcome T` — e saber isso exige ler a assinatura de `at` em
`slice.k`. Por isso um módulo genérico **retém o fluxo de tokens** depois de
processado (spec da ferramenta §3), em vez de descartá-lo.

**A superfície degenerada é calculada aqui** (codegen §7.4, decisão E3). É
função pura de (genérico, argumentos), e o parser precisa dela por dois
motivos: para fechar corretamente — um verbo que sumiu não puxa a instância que
ele devolveria — e para emitir `verb-not-in-instance` quando o programa chama
um verbo ausente.

A ordem importa: **calcular a superfície antes de fechar**. Fechar primeiro
geraria `outcome const char` para um `at` que não existe, que foi exatamente o
erro cometido à mão ao derivar o golden.

**Marcação e propagação de indisponibilidade**

Esta é uma passagem de análise a implementar, não comportamento já entregue pelo dump de instâncias diretas. Para cada instância concreta:

1. Identificar os campos afetados por `const` ou `void`, usando as declarações escritas. `T value` e `T *ptr` têm tratamentos diferentes (§4.3 da spec).
2. Marcar os verbos com operação explícita proibida: escrita no valor constante, leitura/escrita do campo de valor omitido ou assinatura que exige objeto `void` por valor. Guardar a causa e sua posição. Atribuições a campos ordinários, ou ao ponteiro de um campo `const T *ptr`, não são causas proibidas.
3. Registrar arestas apenas para chamadas keel conhecidas. Propagar a marca para os chamadores até não haver nova marca; uma fila de trabalho ou varreduras sucessivas produzem o mesmo ponto fixo. Ciclos não exigem caso especial de rejeição.
4. Suprimir a emissão dos corpos marcados e conservar seus símbolos como indisponíveis, com a razão. Assim o uso recebe diagnóstico específico em vez de virar chamada C desconhecida.
5. Emitir `verb-not-in-instance` em cada chamada reconhecida que permaneceria no programa emitido, apontando o span da chamada no `.k`. As chamadas internas dos corpos suprimidos explicam a propagação; não invalidam sozinhas um import que não use esses verbos.

**Mecanismo único.** Assinaturas que exigem objeto `void` por valor (por exemplo, `T value` como parâmetro com `T = void`) e operações proibidas no corpo alimentam a mesma marca de indisponibilidade. Retorno `void`, lista de parâmetros `(void)` e ponteiro `void *` continuam válidos. Não se transforma um parâmetro inválido em outro tipo para contornar a regra, nem se emite seu protótipo C inválido. Símbolos indisponíveis são conservados nos metadados do parser para diagnóstico, não como referências indefinidas delegadas ao linker. A validação geral do C continua a cargo do compilador C.

A causa acompanha a instância, não o nome genérico global: `set` pode existir em `buffer char` e estar indisponível em `buffer const char`. A análise não prova alcance de ramos C, não interpreta funções C opacas e não segue aliases de ponteiros. `static_assert(false)` não substitui a passagem: falha na definição da função C, não apenas no uso; `__LINE__` dentro do corpo não adquire automaticamente a linha do chamador.

### 5.1 A posição de criação

Cada instância guarda a posição do **primeiro uso** que a criou. É o que
alimenta a nota de instanciação do backend §6.1:

```plain
coll.k:14:12: error: invalid operands to binary +
sim.k:7:1: note: in the instantiation of coll.stack at geom.Point
```

"Primeiro" é na ordem de resolução, que é a ordem do fonte — determinística,
como tudo o mais.

---

## 6. Resolver uma operação

A spec §4.4 dá a ordem, e ela é curta:

```plain
1. verbo do tipo conhecido do contêiner, na aridade escrita
2. função do módulo qualificador, na aridade escrita
3. verbo pertence a outro módulo         → wrong-qualifier
   verbo existe no genérico, não na
   instância escrita                     → verb-not-in-instance
   senão                                 → emite a chamada para o C validar
```

A **posição de contêiner** é a produção `container` da spec §2.2, e é onde o
parser tem que resistir à tentação de ser esperto: uma chamada C desconhecida,
um cast, uma expressão arbitrária **não** fornecem identidade de contêiner.
O diagnóstico é `not-a-container-expression`, e ele é uma recusa, não um
fallback.

A adaptação de argumento — o `&` que o parser insere — vem do **parâmetro
declarado no callee**, nunca do call site (spec §4.4). Isso significa que
resolver uma chamada exige a interface do módulo chamado, e é a segunda metade
do backend §7.2 que é fácil de perder.

---

## 7. Onde cai cada verificação

O parser é dono de quase todo o catálogo. A tabela agrupa por passagem, que é o
que a implementação precisa saber:

| Passagem | Diagnósticos |
| --- | --- |
| lexer | `literal-with-newline`, `define-over-keel-name`, `define-over-keel-word`; e, no consumidor estrutural que pareia os delimitadores por alternativa (`parser_delimiters.c`, na carga), `unmatched-delimiter` e `delimiter-mismatch-across-branches` |
| 1 cabeçalho | `missing-module`, `module-path-mismatch`, `invalid-stem`, `circular-import`, `symbol-collision`, `duplicate-alias`, `import-clause-order`, `duplicate-injected-name`, `nested-extern-c`, `alias-type-collision` |
| 2 coleta | `modifier-outside-generic`, `parameter-name-reuse`, `modifier-named-instance`, `pub-static`, `inline-without-visibility`, `static-on-type`, `canonical-name-collision`, `undeclared-tags`, `duplicate-tag`, `unnamed-tags`, `nonconstant-dim`, `dim-below-one` |
| 3 resolução | todo o resto: contêiner, aridade, protocolo, `else`, `match`, `parallel`, `array`, `ref`, `constexpr`, `verb-not-in-instance` |
| emissor | `name-too-long`, `reserved-name` |
| backend, em execução | os 9 `debug` |

**`symbol-collision` é da passagem 1 e não da 2** porque compara o módulo
contra o fecho de imports, e o fecho só existe depois que todos carregaram.

---

## 8. Testes

O motor não abre arquivo (desenho do cgen §3.1), e é isso que torna o teste do
parser barato:

```c
KModule *mods[] = { mock("keel.slice", SLICE_SRC), … };
k_process(src, "app.cfg", true, mock_loader(mods), &diag, &out);
```

Três famílias, na ordem em que valem a pena:

1. **Reconhecimento.** Pares (fonte, lista de declarações reconhecidas). É onde
   a tabela da §4 é exercitada, e onde `int (*f)(void)` tem que continuar
   opaco.
2. **Diagnóstico.** Um fonte por identificador do catálogo, afirmando o
   identificador emitido e a posição. São os casos de falha que o golden ainda
   não tem — e a §7 do [`diag-design.md`](diag-design.md) diz como agrupá-los
   sem escrever 133 casos.
3. **Fecho de instâncias.** Dado um `.k`, o conjunto fechado tem que ser
   exatamente o esperado. O caso de regressão já existe: a base fecha em 7
   instâncias além das que os módulos declaram, e isso foi calculado à mão
   (codegen §13, C2).

---

## 9. Decisões deste documento

| | Decisão | Por quê |
| --- | --- | --- |
| P1 | Tudo em arena por invocação, sem liberação por nó | regra arquitetural mantida; alocação migrada para arena; vetores pequenos e limites configuráveis permanecem |
| P2 | Tabela de símbolos ordenada, iteração por inserção | a ordem de emissão é a de declaração; guardar a ordem duas vezes é onde ela diverge |
| P3 | Três passagens, não uma com adiamento | o adiamento dá o mesmo resultado com mais estado, e o estado é onde o determinismo escapa |
| P4 | Recuperação por ressincronização, sem reparo | nada é escrito quando há `error`, então a árvore não precisa ficar correta — só não travar nem inventar símbolo |
| P5 | A superfície degenerada é calculada antes do fecho | fechar primeiro geraria instância para verbo que não existe; foi o erro cometido à mão ao derivar o golden |
| P6 | A saída do parser é `KModuleDecl` + lista de `KTopDecl`/`KIsland` (§2.3), não uma árvore de C | é a estrutura que dá tipo ao `KModuleDecl *decl` que o codegen já assume, e ao que o despejo do §3.2 imprime — sem inventar um segundo mecanismo só para depurar |

---

## 10. Pendências

| | Onde | Divergência |
| --- | --- | --- |
| Q2 | spec §4.4 × este documento | a ordem de resolução tem três passos e o `verb-not-in-instance` entrou como caso do passo 3; se um dia houver um quarto receptor de verbo, a ordem precisa ser reenunciada em vez de emendada |
| Q3 | §3.2 × `cgen-tool.md` §9 | **Resolvida na implementação:** a nomeação necessária ao despejo vive em `engine/names.c`; o marco M2/M3 abaixo do plano original fica como histórico |

Resolvida em 2026-09-22: Q1. A spec §2.3 agora diz o que fazer no EOF sem
delimitador aberto: `unexpected-eof`, distinto de `unmatched-delimiter`
(que continua cobrindo o caso com delimitador aberto pendente).
