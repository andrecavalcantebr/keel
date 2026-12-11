<!--
   FILE: L4-emissor-nucleo.md
   DESC: o núcleo de texto do emissor em keel (nível 1)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L4 — o núcleo de texto do emissor em keel (nível 1)

Continuação do porte (plano `design/cgen-em-keel.md`, Fase 4 pelo núcleo). **Leia antes**:
os relatórios `tools/agents/reports/L1-lexer-em-keel.md`, `L2-names-instances-ast.md` e
`L3-parser-declaracoes.md` (o `cgen` ensinou: `static` de função vira `priv`; local com o nome
de um módulo importado ou de uma `pub` do mesmo módulo colide ou dá `keel-name-shadowed`;
wrapper que só repassa um view devolvido por outro módulo keel pode pedir `parent`/`child`;
`priv extern_c { ... }` mantém uma função C com o nome antigo; nome com prefixo `keel_`/`KEEL_`
é reservado; **dentro de um `.k` as chamadas a outros módulos keel se escrevem à moda keel**,
`emit.shared.tok(...)`, **e as tabelas de renomeação de C só valem para o C que sobra**),
as três últimas seções de `design/cgen-em-keel-logbook.md`, e os módulos já portados.

## Objetivo

Portar, **sem mudar o comportamento** (nível 1: o corpo continua C):

| Arquivo hoje (`engine/emit/`) | vira | módulo |
| :-- | :-- | :-- |
| `writer.c` (76) | `writer.k` | `emit.writer` |
| `mangle.c` (103) | `mangle.k` | `emit.mangle` |
| `emit_core.c` (310) | `shared.k` | `emit.shared` |
| `lines.c` (274) | `lines.k` | `emit.lines` |
| `decls.c` (507) | `decls.k` | `emit.decls` |

Os outros arquivos de `emit/` **ficam em C** nesta tarefa (inclusive `core.c`, que não é o
`emit_core.c`).

## Regra de nomes

Raiz dos módulos: `src/engine`; o módulo `emit.writer` está em `src/engine/emit/writer.k`, e o
nome C de uma função `pub` é o módulo pontuado com `_` + `_` + o nome: `emit_writer_init`.

- `emit.shared`, `emit.lines`, `emit.decls`: toda função pública `k_em_<x>` do arquivo vira a
  função `<x>` do módulo: C `emit_shared_<x>`, `emit_lines_<x>`, `emit_decls_<x>`.
- `emit.writer`: `k_writer_init`→`init`, `k_emit_raw`→`raw`, `k_emit_at`→`at`,
  `k_writer_len`→`len` (C: `emit_writer_init`, `emit_writer_raw`, `emit_writer_at`,
  `emit_writer_len`).
- `emit.mangle`: `k_mangle_module`→`module_name`, `k_mangle_decl`→`decl`, `k_mangle_path`→`path`,
  `k_mangle_instance_path`→`instance_path`, `k_mangle_guard`→`guard`, `k_mangle_entry`→`entry`
  (C: `emit_mangle_<nome>`).
- Se o nome natural for uma palavra do keel (spec §2.2) ou colidir com uma `priv`/local, mude-o
  (por exemplo sufixo `_of`) e **registre no relatório**. Uma `static` de função vira `priv`.
- Uma função pública que continua sem módulo (por exemplo a que `emit.h` declara para o resto
  do `cgen`) segue a mesma regra; as de `emit.h` (`k_emit_file`, `k_emit_instance`...) estão
  em `emit.c`/`files.c`/`instance.c`, que **não** são portados aqui: não as toque.
- **Faça a tabela completa antes de editar**: gere a lista com `grep` das definições não
  `static` dos cinco arquivos, escreva-a no começo do relatório (`antigo → módulo.nome →
  nome C`), e só então mexa. Ordene os `sed` do nome mais longo para o mais curto (um nome é
  prefixo de outro), com `\b`.

## Arquivos

Pode criar, mover (`git mv`), editar e apagar só isto:

- os cinco arquivos acima; `emit/writer.h`, `emit/mangle.h` e `emit/emit_internal.h`
  (cabeçalhos: ver abaixo)
- as **chamadas** das funções renomeadas em `tools/cgen/src/**/*.c|h|k` e `test/cgen/**/*.c|sh|py`
- nos testes unitários `test/cgen/unit/emit/*.sh`, o `SRC=` que apontava para um `.c` portado
  passa a apontar para o C gerado (`tools/cgen/gen-k/engine/emit/emit_<módulo>.c`)
- `tools/cgen/src/engine/README.md`, linhas das tabelas que citam os arquivos movidos
- `tools/cgen/bootstrap/` (só por `make -C tools/cgen bootstrap`)
- `tools/agents/reports/L4-emissor-nucleo.md`

Não toque em normativos, `golden/`, `Makefile`, `.gitignore`; não faça commit.

## Cabeçalhos (o desenho de sempre)

- `writer.h` e `mangle.h`: ficam com os tipos (`KWriter`) e os `#include`, sem os protótipos das
  funções que viram módulo, e com a documentação de cada função indo para o `.k`. Renomeie-os
  para `writer_types.h` e `mangle_types.h` **só se** o cabeçalho gerado do módulo colidir com o
  caminho (`engine/emit/emit_writer.h` não colide com `writer.h`: se não colide, deixe os nomes).
- `emit_internal.h` → `emit_types.h` (`git mv`): os tipos, as macros (`NAME_CAP`, `LINE_CAP`...),
  `Edit`, `Emit`, e os protótipos das funções que **continuam em C**, sem os dos cinco módulos.
  Novo `emit_internal.h` (fachada): inclui `emit_types.h` e os cabeçalhos **gerados** dos
  módulos. Quem incluía `engine/emit/emit_internal.h` continua incluindo.
- Em cada `.k`: `import_c "engine/emit/emit_types.h";` (nunca pela fachada, que daria ciclo de
  inclusão). `static inline` de cabeçalho ficam em C.

## Passos sugeridos

1. Gere a tabela (acima). 2. `git mv` e converta um módulo por vez, na ordem `writer`,
`mangle`, `shared`, `lines`, `decls`; compile a cada um. 3. Renomeie as chamadas, ajuste
cabeçalhos, `SRC=`, README. 4. `make -C tools/cgen bootstrap`; `sh test/cgen/bootstrap.sh`.
5. `sh tools/agents/verify.sh compare /tmp/keel-snap-L4`.

## Aceitação

- `sh tools/agents/verify.sh compare /tmp/keel-snap-L4` termina com `ALL OK`.
- `sh test/cgen/bootstrap.sh` → `bootstrap/ is current`.
- Nenhum nome antigo da tabela em `tools/cgen/src` e `test/cgen` (`grep -rnw`, comentários
  inclusive); os cinco `.c` não existem mais.

## Relatório (`tools/agents/reports/L4-emissor-nucleo.md`, em pt-BR)

A tabela de nomes; o que mudou por arquivo; linhas antes/depois por módulo; saída final de
`verify.sh` e `bootstrap.sh`; **cada dificuldade com o `cgen`** (mensagem, o que tentou, o que
funcionou); cada troca de `#include` para quebrar ciclo; dúvidas e incoerências. Se o `cgen`
recusar uma forma que devia aceitar, escreva o repro mínimo e use o contorno mais simples, com
`/* WORKAROUND: <achado> */`. Se o cartão mandar algo que não existe, registre e siga pelo
caminho mais simples.
