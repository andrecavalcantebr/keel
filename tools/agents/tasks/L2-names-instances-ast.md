<!--
   FILE: L2-names-instances-ast.md
   DESC: `names`, `instances` e `ast` em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L2 — `names`, `instances` e `ast` em keel (nível 1)

Continuação da Fase 1 do plano `design/cgen-em-keel.md`. Leia **antes**:
`tools/agents/reports/L1-lexer-em-keel.md` (o que o lexer ensinou: `static` de função vira
`priv`; tirar o prefixo cria colisão entre local e função; um local com o nome de um módulo
dá `keel-name-shadowed`; uma `static` com o nome de uma `pub` colide), a seção "Fase 1 — o
lexer" de `design/cgen-em-keel-logbook.md`, e os módulos já portados
(`tools/cgen/src/engine/lexer.k`, `token.k`, `diag.k`) como modelo.

## Objetivo

Portar `engine/names.c` (168 linhas), `engine/instances.c` (128) e `engine/ast.c` (520) para
módulos keel, **sem mudar o comportamento**. É nível 1: o corpo continua C; muda o cabeçalho
(`module`, `import`, `import_c`, `pub`/`priv`), os nomes, e as chamadas para módulos keel já
portados (`lexer`, `token`, `diag`), que passam à forma keel (`token.is_ident(t)`,
`lexer.next(&lx, &pp)`, `diag.emit(...)`).

## Arquivos

Pode criar, mover (`git mv`), editar e apagar só isto:

- `tools/cgen/src/engine/names.k`, `instances.k`, `ast.k` (de `names.c`, `instances.c`, `ast.c`;
  use `git mv`)
- `tools/cgen/src/engine/ast.h` → `ast_types.h` (`git mv`), e apagar `names.h` e `instances.h`
  (`git rm`: o cabeçalho gerado de cada módulo os substitui)
- as **chamadas** das funções renomeadas (tabela abaixo) em `tools/cgen/src/**/*.c|h` e
  `test/cgen/**/*.c|sh|py`
- `tools/cgen/bootstrap/` (só por `make -C tools/cgen bootstrap`)
- `tools/agents/reports/L2-names-instances-ast.md`

Não toque em normativos, `golden/`, `Makefile`, `.gitignore`; não faça commit. O `Makefile`
já está pronto (raiz única `src/engine`, módulos pontuados, `gen-k/.stamp`).

## Contrato

### Os módulos e os nomes

O nome C de uma função `pub` é *módulo* + `_` + *nome*. Aqui o módulo não tem ponto.

| Módulo | Função antiga → nome keel (nome C) |
| :-- | :-- |
| `names` | `k_name_normalize`→`normalize` (`names_normalize`); `k_primitive_name`→`primitive` (`names_primitive`); `k_c_arith_word`→`c_arith_word` (`names_c_arith_word`); `k_c_words_primitive`→`c_words_primitive` (`names_c_words_primitive`); `k_module_qualifier`→`module_qualifier` (`names_module_qualifier`); `k_symbol_resolve_plain`→`resolve_plain` (`names_resolve_plain`); `k_symbol_resolve`→`resolve` (`names_resolve`); `k_mangle_symbol`→`mangle` (`names_mangle`) |
| `instances` | `k_collect_instances`→`collect` (`instances_collect`); `k_spec_symbol`→`spec_symbol` (`instances_spec_symbol`) |
| `ast` | `k_parse_ast`→`parse` (`ast_parse`); `k_parse_headers`→`parse_headers` (`ast_parse_headers`); `k_collect_ast`→`collect` (`ast_collect`); `k_ast_decl_slots`→`decl_slots` (`ast_decl_slots`); `k_ast_index_decls`→`index_decls` (`ast_index_decls`); `k_ast_decl_named`→`decl_named` (`ast_decl_named`) |

As funções `static` de cada arquivo viram `priv` (o C gerado as deixa `static`, com o prefixo
do módulo). Tabelas e variáveis `static` ficam `static`. **Cuidado**: um parâmetro ou local
com o nome de um módulo importado, ou de uma função `pub` do próprio módulo (`ast`,
`names`, `lexer`, `token`...), colide ou dá `keel-name-shadowed`: renomeie o local.

`names.c` tem um local `KLexer lexer;` — renomeie (`lx`).

### Cabeçalhos

- `ast.h` vira `ast_types.h`: fica com `struct KAst` e os `#include`, e com os protótipos
  das funções que **continuam em C em outros arquivos** (`k_lexemes`, `k_resolve_imports`,
  `k_check_delimiters`, `k_dump_ast`), **sem** os protótipos das seis funções de `ast`
  que viram módulo. Guarda de inclusão renomeada (`CGEN_ENGINE_AST_TYPES_H`).
- Quem incluía `engine/ast.h`, `engine/names.h` ou `engine/instances.h` continua incluindo o
  mesmo caminho: agora é o cabeçalho **gerado** (`gen-k/engine/ast.h` etc., achado por
  `-I gen-k`), que traz os tipos por `import_c`. Em cada `.k`:
  `import_c "engine/ast_types.h";` (e o que `names.h`/`instances.h` incluíam:
  `engine/loader.h`...).
- Atenção a ciclo de inclusão: `ast_types.h` não pode incluir (direta ou indiretamente)
  `engine/ast.h` (o gerado). Se `loader.h` ou outro cabeçalho incluir `engine/ast.h` e
  precisar só do tipo, troque para `#include "engine/ast_types.h"` ou uma declaração
  antecipada `struct KAst;`. Registre cada troca no relatório.
- Em `ast.k`, `instances.k`, `names.k`: `import diag;`, `import lexer;`, `import token;` só
  se o módulo chama essas funções.

### Renomear as chamadas fora dos módulos

`\b` nos `sed`. Só os nomes desta lista (outros `k_*`, como `k_lexemes`,
`k_resolve_imports`, `k_check_delimiters`, `k_dump_ast`, `k_symtab_*`, `k_em_*`, ficam):

```
k_name_normalize→names_normalize        k_primitive_name→names_primitive
k_c_arith_word→names_c_arith_word       k_c_words_primitive→names_c_words_primitive
k_module_qualifier→names_module_qualifier
k_symbol_resolve_plain→names_resolve_plain   k_symbol_resolve→names_resolve
k_mangle_symbol→names_mangle
k_collect_instances→instances_collect   k_spec_symbol→instances_spec_symbol
k_parse_ast→ast_parse   k_parse_headers→ast_parse_headers   k_collect_ast→ast_collect
k_ast_decl_slots→ast_decl_slots   k_ast_index_decls→ast_index_decls   k_ast_decl_named→ast_decl_named
```

Onde: `tools/cgen/src`, `test/cgen`. Confira com `grep -rnw` que nenhum nome antigo
sobrou. **Atenção:** comentários e mensagens que citam o nome antigo (`k_ast_index_decls`
em `ast_types.h`) também são renomeados.

## Passos sugeridos

1. `git mv` e converta um módulo por vez, nesta ordem: `names`, `instances`, `ast`
   (cada um só importa os já feitos e os do lexer).
2. Depois de cada módulo: `make -C tools/cgen 2>&1 | grep -E "error|warning:"` vazio.
3. Renomeie as chamadas, ajuste os cabeçalhos, `make -C tools/cgen bootstrap`,
   `sh test/cgen/bootstrap.sh`.
4. `sh tools/agents/verify.sh compare /tmp/keel-snap-L2` (retrato tirado antes).

## Aceitação

- `sh tools/agents/verify.sh compare /tmp/keel-snap-L2` termina com `ALL OK`.
- `sh test/cgen/bootstrap.sh` → `bootstrap/ is current`.
- `ls tools/cgen/src/engine/{names,instances,ast}.c` não encontra nada;
  `names.h` e `instances.h` não existem mais em `src/engine/`.
- Nenhum nome antigo da tabela em `tools/cgen/src` e `test/cgen`.

## Relatório (`tools/agents/reports/L2-names-instances-ast.md`, em pt-BR)

O que mudou por arquivo; linhas de C antes e de `.k` depois por módulo; a saída final de
`verify.sh` e de `bootstrap.sh`; **cada dificuldade com o `cgen`** (mensagem, o que tentou, o
que funcionou); toda troca de `#include` feita para quebrar ciclo; dúvidas e incoerências.
Se o `cgen` recusar uma forma que devia aceitar, escreva o repro mínimo (é um achado do porte)
e use o contorno mais simples, com `/* WORKAROUND: <achado> */`.
