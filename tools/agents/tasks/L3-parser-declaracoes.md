<!--
   FILE: L3-parser-declaracoes.md
   DESC: as declarações do parser em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L3 — as declarações do parser em keel (nível 1)

Continuação da Fase 1 de `design/cgen-em-keel.md` (a "Fase 2" do plano nos módulos de
declarações). **Leia antes**: `tools/agents/reports/L1-lexer-em-keel.md` e
`tools/agents/reports/L2-names-instances-ast.md` (o que o `cgen` ensinou nos dois portes
anteriores: `static` de função vira `priv`; um local com o nome de um módulo importado ou de
uma função `pub` do mesmo módulo dá `keel-name-shadowed` ou colide no C; um wrapper que só
repassa a chamada de outro módulo keel e devolve view pode pedir `parent`/`child`;
`priv extern_c { ... }` mantém uma função C com o nome antigo, sem prefixo), as duas últimas
seções do `design/cgen-em-keel-logbook.md`, e os módulos já portados (`engine/lexer.k`,
`token.k`, `ast.k`, `names.k`) como modelo.

## Objetivo

Portar para keel, **sem mudar o comportamento** (nível 1: o corpo continua C):

| Arquivo hoje | vira | módulo |
| :-- | :-- | :-- |
| `engine/parser/parser_scan.c` (116) | `engine/parser/scan.k` | `parser.scan` |
| `engine/parser/parser_header.c` (260) | `engine/parser/header.k` | `parser.header` |
| `engine/parser/parser_declarator.c` (358) | `engine/parser/declarator.k` | `parser.declarator` |
| `engine/parser/parser_decls.c` (577) | `engine/parser/decls.k` | `parser.decls` |
| `engine/parser/parser_delimiters.c` (112) | `engine/parser/delimiters.k` | `parser.delimiters` |
| `engine/parser/parser_dump.c` (178) | `engine/parser/dump.k` | `parser.dump` |
| `engine/parser/parser_keel.c` (111) | `engine/parser/keel.k` | `parser.keel` |

`parser_islands*.c` **não** entram (ficam em C). O nome C de uma função `pub` é o módulo
pontuado com `_` + `_` + o nome: `parser.scan` + `opaque_until` → `parser_scan_opaque_until`.

## Arquivos

Pode criar, mover (`git mv`), editar e apagar só isto:

- os sete arquivos acima, e `engine/parser/parser.h` → `engine/parser/parser_types.h`
  (`git mv`) mais um novo `engine/parser/parser.h` (fachada, abaixo)
- as **chamadas** das funções renomeadas (tabela abaixo) em `tools/cgen/src/**/*.c|h|k` e
  `test/cgen/**/*.c|sh|py`
- nos testes unitários `test/cgen/unit/parser/*.sh`, o `SRC=` que apontava para um
  `parser_*.c` portado passa a apontar para o C gerado (`tools/cgen/gen-k/engine/parser/
  parser_<módulo>.c`, ver o nome pela tabela)
- `tools/cgen/src/engine/README.md` (as linhas das tabelas que citam os arquivos movidos)
- `tools/cgen/bootstrap/` (só por `make -C tools/cgen bootstrap`)
- `tools/agents/reports/L3-parser-declaracoes.md`

Não toque em normativos, `golden/`, `Makefile`, `.gitignore`; não faça commit.

## Contrato

### Funções

Nome keel → nome C. Ficam fora da tabela as `static` (viram `priv`, com o prefixo do módulo no
C gerado).

| Módulo | Antigo → nome keel (nome C) |
| :-- | :-- |
| `parser.scan` | `k_scan_opaque_until`→`opaque_until`; `k_scan_braced_opaque`→`braced_opaque`; `k_scan_qualified_name`→`qualified_name`; `k_scan_ident_list`→`ident_list` (C: `parser_scan_<nome>`) |
| `parser.header` | `k_scan_module_decl`→`module_decl`; `k_scan_import`→`import_decl`; `k_scan_import_c`→`import_c_decl`; `k_resolve_imports`→`resolve_imports` (C: `parser_header_<nome>`) |
| `parser.declarator` | `k_scan_declarator`→`scan`; `k_find_declarator_start`→`find_start`; `k_scan_known_type`→`known_type`; `k_scan_known_type_checked`→`known_type_checked`; `k_scan_argument`→`argument` (C: `parser_declarator_<nome>`) |
| `parser.decls` | `k_scan_decl_keel`→`decl_keel`; `k_scan_decl_constexpr`→`decl_constexpr`; `k_scan_decl_typedef`→`decl_typedef`; `k_scan_decl_array`→`decl_array`; `k_scan_struct_decl`→`struct_decl`; `k_scan_tags_decl`→`tags_decl`; `k_scan_modifier_decl`→`modifier_decl`; `k_scan_extent_decl`→`extent_decl`; `k_scan_decl_protocol`→`decl_protocol`; `k_scan_extern_c`→`extern_c_decl`; `k_scan_limit_hit`→`limit_hit`; `k_token_role`→`token_role` (C: `parser_decls_<nome>`) |
| `parser.delimiters` | `k_check_delimiters`→`check` (C: `parser_delimiters_check`) |
| `parser.dump` | `k_dump_ast`→`tree` (C: `parser_dump_tree`) |
| `parser.keel` | `k_parser_keel`→`dump_tokens` (C: `parser_keel_dump_tokens`) |

`k_token_is_qual_c` (static em `parser_declarator.c`) não é do lexer e fica `priv`.

Dependências entre módulos keel (não pode haver ciclo): `parser.scan` ← `parser.header`,
`parser.declarator` ← `parser.decls`; `parser.dump` ← `ast`; todos podem importar `lexer`,
`token`, `diag`, `names`. Um módulo só importa o que chama. Chamada entre módulos keel:
`import parser.scan;` e `parser.scan.opaque_until(...)`.

### Cabeçalhos

- `parser.h` → `parser_types.h` (`git mv`): ficam os tipos (`KModuleHeader`, `KImportDecl`,
  `KDeclarator`, `KSpecifier`, `KRole`, ...) e os `#include`, **sem os protótipos** das
  funções que viram módulo. Protótipos de funções que **continuam em C** (os de
  `parser_islands*.c`, por exemplo `k_collect_islands`) ficam em `parser_types.h`. Os
  comentários de documentação de cada protótipo retirado vão para junto da função, no `.k`.
  Guarda: `CGEN_ENGINE_PARSER_TYPES_H`.
- Novo `parser/parser.h`, fachada, inclui `parser_types.h` e os cabeçalhos **gerados** dos
  módulos (por exemplo `#include "engine/parser/parser_scan.h"`; o gerado de
  `parser.header` é `engine/parser/parser_header.h`, no diretório `gen-k/engine/parser/`).
  Quem incluía `engine/parser/parser.h` continua incluindo.
- Em cada `.k`, os tipos entram por `import_c "engine/parser/parser_types.h";` (nunca pela
  fachada: ciclo de inclusão). Ao final, `ast.k` e qualquer `.k` portado antes que inclua
  `engine/parser/parser.h` por `import_c` devem passar a usar `parser_types.h`, se a fachada
  causar ciclo; registre cada troca.
- A função `static` `scan_limit` de `decls.c` é estado de arquivo: continua `static` (ver o
  caderno de atrito: S2).

### Renomear as chamadas

`\b` nos `sed`; só estes nomes (os outros `k_*` ficam):

```
k_scan_opaque_until→parser_scan_opaque_until     k_scan_braced_opaque→parser_scan_braced_opaque
k_scan_qualified_name→parser_scan_qualified_name k_scan_ident_list→parser_scan_ident_list
k_scan_module_decl→parser_header_module_decl     k_scan_import_c→parser_header_import_c_decl
k_scan_import→parser_header_import_decl          k_resolve_imports→parser_header_resolve_imports
k_scan_declarator→parser_declarator_scan         k_find_declarator_start→parser_declarator_find_start
k_scan_known_type_checked→parser_declarator_known_type_checked
k_scan_known_type→parser_declarator_known_type   k_scan_argument→parser_declarator_argument
k_scan_decl_keel→parser_decls_decl_keel          k_scan_decl_constexpr→parser_decls_decl_constexpr
k_scan_decl_typedef→parser_decls_decl_typedef    k_scan_decl_array→parser_decls_decl_array
k_scan_struct_decl→parser_decls_struct_decl      k_scan_tags_decl→parser_decls_tags_decl
k_scan_modifier_decl→parser_decls_modifier_decl  k_scan_extent_decl→parser_decls_extent_decl
k_scan_decl_protocol→parser_decls_decl_protocol  k_scan_extern_c→parser_decls_extern_c_decl
k_scan_limit_hit→parser_decls_limit_hit          k_token_role→parser_decls_token_role
k_check_delimiters→parser_delimiters_check       k_dump_ast→parser_dump_tree
k_parser_keel→parser_keel_dump_tokens
```

Faça `k_scan_known_type_checked` e `k_scan_import_c` **antes** de `k_scan_known_type` e
`k_scan_import` (um nome é prefixo do outro; `\b` não os separa quando há `_`). Confira com
`grep -rnw` que nenhum nome antigo da tabela sobrou (nem em comentários).

## Passos sugeridos

1. `git mv` um módulo por vez, na ordem de dependência: `scan`, `header`, `declarator`,
   `decls`, `delimiters`, `dump`, `keel`. Compile a cada um
   (`make -C tools/cgen 2>&1 | grep -E "error|warning:"` vazio).
2. Renomeie as chamadas, ajuste `parser.h`, os `SRC=` dos testes, o README.
3. `make -C tools/cgen bootstrap` e `sh test/cgen/bootstrap.sh`.
4. `sh tools/agents/verify.sh compare /tmp/keel-snap-L3`.

## Aceitação

- `sh tools/agents/verify.sh compare /tmp/keel-snap-L3` termina com `ALL OK`.
- `sh test/cgen/bootstrap.sh` → `bootstrap/ is current`.
- `ls tools/cgen/src/engine/parser/` mostra os `.k` novos, `parser.h`, `parser_types.h` e só
  os `parser_islands*.c`/`.h` de `.c` (nenhum dos sete portados).
- Nenhum nome antigo da tabela em `tools/cgen/src` e `test/cgen`.

## Relatório (`tools/agents/reports/L3-parser-declaracoes.md`, em pt-BR)

O que mudou por arquivo; linhas de C antes e de `.k` depois por módulo; saída final de
`verify.sh` e `bootstrap.sh`; **cada dificuldade com o `cgen`** (mensagem, o que tentou, o que
funcionou); cada troca de `#include` feita para quebrar ciclo; dúvidas e incoerências. Se o
`cgen` recusar uma forma que devia aceitar, escreva o repro mínimo (é um achado do porte) e use
o contorno mais simples, com `/* WORKAROUND: <achado> */`. Se o cartão mandar algo que não
existe (como aconteceu com `k_lexemes` no L2), **registre e siga pelo caminho mais simples**.
