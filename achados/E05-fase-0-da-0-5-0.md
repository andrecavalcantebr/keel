# E05 — achados da Fase 0 da 0.5.0

**Em 2026-11-27 (branch 0.5.0).** Origens: `../keel_libs/Achados/` (achados 1 a 3 da 0.4.2) e `../xprk/keel-achados.md` (item 3).

| Achado | O que era | Resolução |
|---|---|---|
| keel_libs 1 | `.type.h` de instância genérica sem o include de tipo de outro módulo guardado por ponteiro | `instance.c` (`arg_is_tag_ref`); golden 091 |
| keel_libs 2 | módulo com o nome de um tipo que ele declara: o placeholder do §2.5 escondia o `typedef` | `exports()` e `k_symbol_resolve`; golden 092 |
| keel_libs 3, causa 1 | `cursor-type-mismatch` falso com cursor `typedef` de tipo simples | `isl_kt_from_text_depth`; golden 093 |
| keel_libs 3, causa 2 | `walk` sobre `typedef` importado de instância: `implementation-limit` | busca do protocolo pela cadeia de nomes (spec §5.1 regra 3, §4.3 regra 15); `walk`, `foreach`, `x[i]`, `x[a..b]`; goldens 095, 097, 098, 099; diag `typedef-chain` |
| xprk 3 | `static void f()` sem `pub`/`priv` entrava no `.h` e avisava `-Wunused-function`; `priv static` saía `static static` | `static` sem `pub` é `priv` (spec §4.1 regra 4); golden 094 |
| pendência `main` | `main.helper(...)` dentro de `module main` (e `foo.helper(...)` em qualquer módulo) não era reescrito | `isl_own_qualified_name`; golden 096 |

## Abertos, descobertos no caminho

- **Módulo e tipo com o mesmo nome, usados de fora só por subscrito.** `module bview` com `pub typedef ... bview;`, e outro módulo escreve `bview b = ...; b[0]`: o `.c` sai sem `#include "bview.h"` e o C não compila. Com um verbo chamado (`walk`) o include aparece. Família do achado 2 da keel_libs.
- **A cadeia de nomes só olha o nome com que o contêiner foi declarado quando o caminho é um identificador** (`b[0]`, `walk (... : b)`). `s.campo[i]` e `p->campo[i]` seguem o tipo base, porque o tipo do campo não guarda o nome do `typedef` com que foi escrito.
- **A cadeia ainda não vale para funções sobre protocolo (§4.14).** O caminho é outro (`isl_record_protocol_seed_plain`).
- **O cursor do `walk` sobre um módulo especializado** não é conferido contra o `begin` desse módulo (`cursor-type-mismatch` olha só o da instância); o compilador C valida.
