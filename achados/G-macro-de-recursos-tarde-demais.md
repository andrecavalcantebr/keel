<!--
   FILE: G-macro-de-recursos-tarde-demais.md
   DESC: achado G, a macro de teste de recursos sai depois do prelúdio
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# G. A macro de teste de recursos sai tarde demais

**Situação:** contornado; estudo futuro (André, 2026-12-11).
**Origem:** porte do cgen, 2026-12-11. **Reconferido:** 2026-12-25, `4c01207a`.

```keel
module p6;
#define _POSIX_C_SOURCE 200809L
import_c <unistd.h>;
pub long f(char *b) { return (long)readlink("/x", b, 1); }
```

Com `-std=c11`, o compilador C avisa `implicit declaration of function 'readlink'`.

**Causa.** No C gerado, o `#define` sai depois de `#include "keel.type.h"`, que já
incluiu `<stdint.h>`. A glibc fixa as macros nesse ponto.

**Contorno.** `-D_POSIX_C_SOURCE=200809L` na linha de comando, como o `Makefile`
do cgen faz.

**A decidir.** O ideal é repassar o `#define` na posição do fonte, antes de
qualquer `#include`. O emissor compõe dois includes (`.h` e `.type.h`), e a
mudança pede cuidado.
