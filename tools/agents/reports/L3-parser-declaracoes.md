<!--
   FILE: L3-parser-declaracoes.md
   DESC: L3: as declarações do parser em keel (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L3: as declarações do parser em keel (nível 1): relatório

**Estado: passou a aceitação `verify.sh compare`, com duas ressalvas do cartão** (ver "Dúvidas
e incoerências do cartão"): um comentário em `test/cgen/diag/groupscope/g.k` ainda cita um nome
antigo (fora do escopo de arquivos do cartão), e os blocos de documentação que ficam acima dos
tipos em `parser_types.h` não foram separados por função. Nada foi commitado.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L3`:

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L3
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
16 modules, bootstrap/ is current
```

`ls tools/cgen/src/engine/parser/`: `declarator.k decls.k delimiters.k dump.k header.k keel.k
parser.h parser_islands.c parser_islands_checks.c parser_islands_closure.c parser_islands_flow.c
parser_islands_index.c parser_islands_internal.h parser_islands_types.c parser_types.h scan.k`.
Os sete módulos portados não têm mais `.c` nesse diretório, e só os `parser_islands*` ficaram em C.

Verificação dos nomes antigos (`grep -rnwE` da tabela): nenhuma ocorrência em `tools/cgen/src`
e `test/cgen` exceto um caso: um comentário em `test/cgen/diag/groupscope/g.k` (ver as dúvidas).
`tools/cgen/bootstrap/` já foi regenerado e não tem mais nenhum deles.

## Linhas por módulo (C antes, `.k` depois)

| Antigo (HEAD) | linhas | Novo | linhas |
| :-- | --: | :-- | --: |
| `parser_scan.c` | 116 | `scan.k` (`parser.scan`) | 176 |
| `parser_header.c` | 260 | `header.k` (`parser.header`) | 274 |
| `parser_declarator.c` | 358 | `declarator.k` (`parser.declarator`) | 398 |
| `parser_decls.c` | 577 | `decls.k` (`parser.decls`) | 600 |
| `parser_delimiters.c` | 112 | `delimiters.k` (`parser.delimiters`) | 119 |
| `parser_dump.c` | 178 | `dump.k` (`parser.dump`) | 183 |
| `parser_keel.c` | 111 | `keel.k` (`parser.keel`) | 123 |
| `parser.h` | 609 | `parser_types.h` (tipos) + `parser.h` (fachada, 16) | 424 + 16 |

Os aumentos vêm dos cabeçalhos `module`/`import_c`/`import`, dos comentários de documentação
movidos das declarações para as funções e das linhas `import_c` dos tipos.

## O que mudou, arquivo por arquivo

- `parser/parser.h` → `parser/parser_types.h` (`git mv`): ficam os tipos, as constantes
  `#define` e os protótipos que continuam em C (`parser_islands*`). Guarda renomeada para
  `CGEN_ENGINE_PARSER_TYPES_H`. Os protótipos das 24 funções que viraram módulo saíram, junto com
  o comentário que estava imediatamente acima deles.
- `parser/parser.h` (novo): fachada. Inclui `parser_types.h` e os cabeçalhos gerados dos
  sete módulos (`parser_scan.h`, `parser_header.h`, `parser_declarator.h`, `parser_decls.h`,
  `parser_delimiters.h`, `parser_dump.h`, `parser_keel.h`). Quem incluía `parser.h` continua
  incluindo.
- `parser/scan.k`, `header.k`, `declarator.k`, `decls.k`, `delimiters.k`, `dump.k`, `keel.k`:
  corpo em C, com `module`, `import_c` (apenas `parser_types.h` e os cabeçalhos do sistema) e
  `import` dos módulos keel usados. `static` de função virou `priv`; funções da tabela, `pub`.
  As chamadas a outros módulos keel usam a forma qualificada (`lexer.next`, `token.is_punct`,
  `names.resolve`, `diag.emit`, `group_depth.init`, `parser.scan.qualified_name` etc.).
- `engine/ast.k`: chamadas às funções do parser trocadas por `parser.header.*`,
  `parser.declarator.*`, `parser.scan.*` e `parser.decls.*`; `import parser.header/scan/declarator/decls;`.
- `engine/instances.k`: chamadas a `parser.scan.qualified_name` e `parser.declarator.known_type(_checked)`;
  dois `import`.
- `engine/ast_types.h`: saíram os protótipos de `k_resolve_imports`, `k_check_delimiters` e
  `k_dump_ast` (funções que agora estão nos módulos `parser.header`, `parser.delimiters` e
  `parser.dump`).
- `engine/lexer/lexer.h`: saiu o protótipo de `k_parser_keel` (agora em `parser.keel`).
  `lexer_types.h`: só um comentário.
- `engine/group_depth.k`, `engine/emit/emit.h`, `emit/mangle.h`, `emit/writer.h`: só comentários
  com os nomes novos.
- `engine/parser/parser_islands*.c`: chamadas renomeadas (C names da tabela); nada mais.
- `tool/tool.c`, `tool/stop_lex.c`, `tool/stop_parse.c`: chamadas renomeadas.
- `engine/README.md`: as linhas da tabela que citam os arquivos movidos (`parser_keel.c`,
  `parser_dump.c`, a linha de `parser/`) e a linha do fluxo com `k_resolve_imports`.
- `test/cgen/unit/parser/*.c` e `*.sh`: chamadas renomeadas; o `SRC=` que apontava para um
  `parser_*.c` portado passa a apontar para `tools/cgen/gen-k/engine/parser/parser_<módulo>.c`.
- `tools/cgen/bootstrap/`: regenerado com `make -C tools/cgen bootstrap` (inclui o novo
  diretório `bootstrap/engine/parser/`).

## Dificuldades com o `cgen` ao compilar os `.k`

Só registro o que o `cgen` disse de fato, na ordem em que apareceu.

1. **`role-missing` no wrapper que devolve `lexer.next` (`declarator.k:32`, `skip_suffix`).**
   - Mensagem: `the body returns something that comes from 'lx': the signature needs 'parent' on
     'lx' [role-missing]`, e a mesma para `child` no resultado.
   - O que tentei: nada antes; o corpo original é `return lexer_next(lexer, pp);`, que virou
     `return lexer.next(lx, pp);`.
   - O que funcionou: `priv child KToken skip_suffix(parent KLexer *lx, const char *closer, TKPpKind *pp)`.
     É o mesmo caso de L2 (dificuldade 1); não montei um repro novo.
2. **`reserved-name` no nome de um local (`header.k:230`).**
   - Mensagem: ``` `keel_name` is in the space of the generated C: names starting with `keel_` or
     `KEEL_` are reserved [reserved-name] ```.
   - O que tentei: nada; o nome era só local em C. Renomeei para `prelude_text`.
   - O que funcionou: a compilação passou. A regra é da spec e o `cgen` a aplicou certo.
3. **`keel-name-shadowed` como aviso (`dump.k:42`).**
   - Mensagem: ``` `module` is a keel word or the qualifier of an import ... [keel-name-shadowed] ```.
   - O que tentei: renomear o local `module` para `owner` (sem tocar em `a->module`, que é campo de `KAst`).
   - O que funcionou: 0 avisos no build (o `verify.sh` exige 0, a linha de base é 0).
4. **`missing-module` (`delimiters.k` e `dump.k`, primeira tentativa).**
   - Mensagem: `a keel file starts with 'module NAME;', before any directive or declaration [missing-module]`,
     apontando para o primeiro `import_c`.
   - O que tentei: nada; foi erro meu, esqueci o `module` ao trocar o `#include` por `import_c`.
   - O que funcionou: pôr `module parser.delimiters;` antes dos `import_c`. Um comentário antes do
     `module` é aceito (`keel.k` tem isso e compila).
5. **Acertos sem aviso do `cgen`** (aceitos como estão): declaração `priv` sem corpo (forward
   declaration de `scan_known_type`, usada por `scan_argument` em recursão mútua); `#define` dentro
   de `.k`; `static` de arquivo com estado (`scan_limit`) e `static` local em função; tabela `static
   const` de `scan.k`; `keel_buffer_*_ptr` (helpers C gerados) chamados direto.

Não é dificuldade do `cgen`, mas registro o que aconteceu no processo:

- O build parado com `Sem regra para processar o alvo 'src/engine/parser/parser_scan.c'` vem de
  `obj/*.d` antigos; `make -C tools/cgen clean` resolve (o `verify.sh` já faz isso).
- Uma primeira versão do `parser_types.h` manteve a guarda `CGEN_ENGINE_PARSER_H` (a mesma da
  fachada). A fachada incluía o tipo, que era pulado, e o gerado reclamava de `KModuleHeader`
  desconhecido. Corrigido com `CGEN_ENGINE_PARSER_TYPES_H`.
- Um script de remoção de protótipos (meu) pegou um intervalo errado num caso e apagou as
  definições de `KRole` e `K_PROTOCOL_MAX_*`. Restaurei `parser_types.h` de `HEAD` e refiz a
  remoção, sem tocar nos `.k` já escritos.

## Renomeações preventivas (não observadas no `cgen`)

Renomeei antes de compilar, pelo que L1 e L2 registraram, estes nomes que o `cgen` recusaria:
parâmetros e locais `lexer`, `token`, `diag`, `module` (que colidem com `import` ou com palavras
de keel); a função `token` local de `delimiters.c` (virou `tok_at`); o local `token` de `dump.c`
(virou `tk`). Não rodei o `cgen` sobre a forma antiga, então isso não é prova.

## Dúvidas e incoerências do cartão

1. **Nomes da tabela em `.k`.** O cartão manda o `sed` (com nomes C, como
   `k_scan_import→parser_header_import_decl`) também em `tools/cgen/src/**/*.k`, mas um `.k` não
   chama `parser_header_import_decl` (é o nome C de uma função keel). Usei a forma keel
   (`parser.header.import_decl(...)`) em `ast.k`, `instances.k` e nos comentários `.k`. Os `.c`,
   `.h`, `.sh` e `.py` receberam os nomes C da tabela.
2. **Colisões com a tabela.** Em `decls.c` havia `static bool limit_hit(...)`, e a tabela manda
   `k_scan_limit_hit→limit_hit`; em `declarator.c` havia `static bool scan(...)`, e a tabela manda
   `k_scan_declarator→scan`. Renomeei os estáticos para `set_limit` e `level`. O cartão não diz
   isso e a fórmula de `priv` com nome igual a `pub` daria `duplicate-verb-arity` (L2).
3. **Nome keel de `k_token_is_qual_c`.** O cartão diz só "fica priv". Usei `priv bool is_qual_c(KToken t)`.
4. **Protótipos fora de `parser.h`.** O cartão não listou os protótipos de `k_resolve_imports`
   (em `ast_types.h`), `k_check_delimiters` e `k_dump_ast` (em `ast_types.h`) e `k_parser_keel`
   (em `lexer/lexer.h`). Tirei de lá e a declaração foi para o cabeçalho gerado do módulo; quem
   chamava (`tool.c`, `stop_lex.c`, `stop_parse.c`) passa a obter pela fachada, sem aviso.
5. **Trocas de `#include` para quebrar ciclo.** Nenhuma foi necessária: `ast.k` e `instances.k`
   continuam com `import_c "engine/parser/parser.h"` (a fachada), e o build não tem ciclo. Os
   `.k` portados usam `import_c "engine/parser/parser_types.h"`, como manda o cartão.
6. **Comentários de documentação não separados.** O cartão pede que a documentação de cada
   protótipo retirado vá para junto da função. Movi os comentários que estavam imediatamente
   acima dos protótipos (`scan`/`known_type`/… não tinham, e `limit_hit`, `token_role` e
   `decl_protocol` ganharam os seus). Os blocos que ficam acima dos **tipos** em `parser_types.h`
   (`decl-module`, `import`, `import_c`, `extern-c`, `decl-modifier`, `decl-tags`, `decl-extent`,
   `decl-struct`, `decl-typedef`, `A first decl-keel`, `decl-array`, `decl-constexpr`) misturam o
   texto do tipo e o da função, e não os separei. Fica pendente, à mão.
7. **Escopo do grep de nomes antigos.** A aceitação manda não haver nomes antigos em `test/cgen`,
   mas o cartão só autoriza `.c|sh|py` ali. O único resto é um comentário em
   `test/cgen/diag/groupscope/g.k` (linha 4). Não toquei, por causa do escopo.
8. **README, corpo do texto.** O cartão fala em "as linhas das tabelas". Atualizei as linhas de
   tabela e a do fluxo. Ficam citados nomes antigos de arquivo no corpo (linhas 209, 265, 354, 355
   e 381: `parser_decls.c`, `parser_header.c`, `parser_delimiters.c`, `parser_declarator.c`).
9. **`parser.dump` não importa `ast`.** O cartão fala em "`parser.dump` ← `ast`". `dump.k` só usa
   os tipos de `ast_types.h` e `instances.spec_symbol`; não chama nada de `ast`, então não o
   importei (o cartão diz "um módulo só importa o que chama").

## Ordem de trabalho

Snapshot tirado antes de qualquer edição (`/tmp/keel-snap-L3`, 228 fontes). Depois: `scan`,
`header`, `declarator`, `decls`, `delimiters`, `dump`, `keel`, cada um com build. Os `.k` de
`ast`, `instances` e dos `tool/` foram ajustados à medida que os módulos chamados subiam.
Bootstrap e `verify.sh compare` só no fim.
