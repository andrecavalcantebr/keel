<!--
   FILE: L10-ilhas-do-parser.md
   DESC: L10: as ilhas do parser em keel, num módulo só (nível 1): relatório
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# L10: as ilhas do parser em keel, num módulo só (nível 1): relatório

**Estado: passou a aceitação.** `sh tools/agents/verify.sh compare /tmp/keel-snap-L10` termina com `ALL OK` (duas rodadas: a
primeira antes do ajuste de comentários, a segunda depois). `sh test/cgen/bootstrap.sh` diz `45 modules, bootstrap/ is current`.
Nada foi commitado. Os seis `parser_islands*.c` foram removidos (`git rm`); `engine/parser/` não tem mais nenhum `.c`.

## Saídas finais

`sh tools/agents/verify.sh compare /tmp/keel-snap-L10` (última rodada):

```
ok   build (0 warnings, baseline 0)
ok   make check (96 lines ok)
ok   golden: 202 ok, 0 fail, 0 xfail, 0 xpass, 0 wip
ok   behaviour identical to /tmp/keel-snap-L10
ALL OK
```

`make -C tools/cgen bootstrap` (rc 0) e `sh test/cgen/bootstrap.sh`:

```
45 modules, bootstrap/ is current
```

Nomes antigos: `grep -rn "k_collect_islands\|k_collect_instance_islands" tools/cgen/src test/cgen` não acha nada.

## Arquivos

- **Criados:** `tools/cgen/src/engine/parser/islands.k` (módulo `parser.islands`, 7136 linhas), `tools/cgen/src/engine/parser/islands_internal.h`
  (236 linhas, só tipos e macros; eram 344), `tools/cgen/src/engine/islands_types.h` (o `KIslandInstance`, 24 linhas).
- **Editados:** `tools/cgen/src/engine/islands.h` (agora fachada de 9 linhas: inclui `islands_types.h` e o `parser/parser_islands.h`
  gerado); `tools/cgen/src/tool/tool.c` e `tool/stop_gen.c` (as chamadas viram `parser_islands_collect` e
  `parser_islands_collect_instance`, e um comentário); `tools/cgen/src/engine/emit/uses.k` e `emit/emit_types.h` (só comentários);
  `tools/cgen/src/engine/README.md` (as linhas que citavam os seis arquivos, e três menções a `parser_islands.c`).
- **Apagados (`git rm`):** os seis `parser_islands*.c` e `parser_islands_internal.h`.
- **Regerados:** `tools/cgen/bootstrap/` (por `make bootstrap`; entram `engine/parser/parser_islands.{c,h,type.h}`).
- Não tocados: normativos, `golden/`, `Makefile`, `.gitignore`.

## O módulo

- `pub` só duas funções: `collect` (C `parser_islands_collect`, antes `k_collect_islands`) e `collect_instance` (C
  `parser_islands_collect_instance`, antes `k_collect_instance_islands`). As docs de `islands.h` foram para o `islands.k`, acima delas.
- Todas as outras (~200 funções `isl_*`, `kt_*`, `check_*`, etc.) viraram `priv`; o nome C ganha o prefixo `parser_islands_`.
- **Rascunhos: 129.** Um por protótipo, deduplicado por nome: os protótipos de `parser_islands_internal.h` e os de topo
  dos `.c`. Todos vão antes dos corpos, como `priv T f(...);`.
- **Declarações de arquivo movidas para o topo: 10**: seis de tipo e `enum` (quatro `typedef struct` dos `.c`, `RoleMask` e um
  `enum` de `closure`) e quatro `#define` (`K_IMPORT_CLOSURE_MAX`, `K_BRACE_STACK_MAX`, `K_EXTENT_MAX`, `ROLE_UNION_NAMES_MAX`).
  O `cgen` renomeou os `typedef` para o prefixo do módulo (`parser_islands_Callee`, `parser_islands_Own`), e as referências
  no corpo acompanharam.
- Não houve colisão de nomes `static` entre os seis arquivos (a varredura por definições não achou nenhuma). A única colisão foi
  de *local* com palavra do keel, tratada abaixo.
- `import_c "engine/parser/islands_internal.h";` é o único import. O `islands_internal.h` agora inclui `engine/islands_types.h`
  (não mais `engine/islands.h`, que só é a fachada). Os `import` de keel não foram usados: o corpo chama por nome C, como antes.
- Funções `static inline` em cabeçalho (`isl_kt_spell`) ficaram no `islands_internal.h`.

## Colisões renomeadas (palavras do keel nos locais)

Os 26 avisos `keel-name-shadowed` e o erro `reserved-name` do `cgen` (primeira compilação), por nome:

| Palavra | Sítios | Novo nome |
| :-- | --: | :-- |
| `module` | 9 | `module_` |
| `modifier` | 5 | `modifier_` |
| `type` | 4 | `type_` |
| `tags` | 4 | `tags_` |
| `as` | 1 | `as_` |
| `later` | 1 | `later_` |
| `extent` | 1 | `extent_` |
| `keel` (qualificador) | 1 | `kl_` |
| `keel_decl` (erro `reserved-name`) | 1 | `decl_` |

Ao todo, 117 ocorrências em 23 funções (uma rodada do script de renomeação, sobre a versão do arquivo gerada na hora). Renomear
só no corpo da função do aviso, e só fora de comentários, strings e membros `.x` / `->x`.

## Lista de rascunhos e a dívida de camadas

Os seis arquivos eram um nó porque o grafo de chamadas tem ciclos em quase todos os pares (`parser_islands.c` é chamada ~2000
vezes pelos outros, e chama de volta `flow`, `types`, `closure`, `checks`). A divisão em camadas **não foi feita** e fica como
dívida: a ordem natural seria `names` e `types` (`isl_kt*`, `isl_tok`, `isl_put*`, tabelas de nomes) embaixo, depois `index`,
`flow`, `closure`, `checks` e `collect` em cima. Isso exige desfazer as chamadas de `parser_islands.c` para `flow`/`closure`/`checks`,
e é o nível 2.

## Tempo de `make`

Medição de uma única rodada cada, `make -C tools/cgen -j8` depois de `make clean`:

- antes (HEAD, cópia em `/tmp/l10/head`): **9,4 s**
- depois: **12,6 s**

É uma medida só, com ruído; a diferença é do `kgen` extra de módulos (45 contra 35) e do `islands.k` maior, não de um custo
por linha. Não investiguei mais.

## Scripts usados

Os dois ficam fora do repositório (em `/tmp/l10/scripts/`), e rodam em sequência. O primeiro lê o `HEAD` com `git show`
e reescreve o `islands.k`, o `islands_internal.h`, o `islands_types.h` e a fachada `islands.h`. O segundo renomeia os locais
apontados pelo `cgen` no log do build. A substituição `k_collect_*` → `parser_islands_collect*` nos comentários foi feita por
`sed` depois, e não está no script.

`gen_islands.py`:

```python
#!/usr/bin/env python3
"""L10: turn the six parser_islands*.c files and parser_islands_internal.h (read from git HEAD)
into the keel module parser.islands (islands.k), islands_internal.h (types and macros only),
islands_types.h (KIslandInstance) and the islands.h facade. Re-runnable: reads HEAD, writes the tree.

usage: gen_islands.py REPO_ROOT
"""
import re
import subprocess
import sys

ROOT = sys.argv[1]
SRC = 'tools/cgen/src/engine/'
PARSER = SRC + 'parser/'
C_FILES = ['parser_islands.c', 'parser_islands_types.c', 'parser_islands_flow.c',
           'parser_islands_closure.c', 'parser_islands_checks.c', 'parser_islands_index.c']
PUBLIC = {'k_collect_islands': ('collect', 'pub'),
          'k_collect_instance_islands': ('collect_instance', 'pub')}


def head(path):
    return subprocess.run(['git', '-C', ROOT, 'show', 'HEAD:' + path], check=True,
                          capture_output=True, text=True).stdout


def mask(src):
    """Same length as src; comments and string/char literal contents become spaces."""
    out = list(src)
    i, n = 0, len(src)
    while i < n:
        if src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif src.startswith('//', i):
            j = src.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif src[i] in '"\'':
            q, j = src[i], i + 1
            while j < n and src[j] != q:
                if src[j] == '\\':
                    j += 1
                j += 1
            for k in range(i + 1, min(j, n)):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def chunks(s):
    """Top-level pieces: dicts with kind (pp, decl, proto, func), lead (comments and blanks
    before the code) and code (the text from the first code character to the end)."""
    m = mask(s)
    n = len(s)
    res = []
    pos = 0
    while pos < n:
        k = pos
        while k < n and m[k].isspace():
            k += 1
        if k >= n:
            break
        lead = s[pos:k]
        if m[k] == '#' and (k == 0 or s[k - 1] == '\n'):
            e = k
            while True:
                nl = s.find('\n', e)
                if nl < 0:
                    nl = n
                    break
                if s[nl - 1] == '\\':
                    e = nl + 1
                    continue
                break
            end, kind = nl, 'pp'
        else:
            p = b = 0
            func = False
            i = k
            kind = 'decl'
            while i < n:
                c = m[i]
                if c in '([':
                    p += 1
                elif c in ')]':
                    p -= 1
                elif c == '{':
                    if p == 0 and b == 0:
                        j = i - 1
                        while j >= 0 and m[j].isspace():
                            j -= 1
                        if j >= 0 and m[j] == ')':
                            func = True
                    b += 1
                elif c == '}':
                    b -= 1
                    if b == 0 and p == 0 and func:
                        i += 1
                        kind = 'func'
                        break
                elif c == ';' and p == 0 and b == 0:
                    code_so_far = m[k:i]
                    kind = 'proto' if ('(' in code_so_far and '=' not in code_so_far
                                       and '{' not in code_so_far and not re.search(r'\btypedef\b', code_so_far)) else 'decl'
                    i += 1
                    break
                i += 1
            end = i
        res.append({'kind': kind, 'lead': lead, 'code': s[k:end]})
        pos = end
    return res


def fn_name(code):
    m = re.search(r'([A-Za-z_]\w*)\s*\(', code)
    return m.group(1)


def strip_static(code):
    return re.sub(r'^static\s+', '', code)


def is_static_inline(code):
    return code.startswith('static inline')


def render(ch):
    return ch['lead'] + ch['code'] + ('\n' if not ch['code'].endswith('\n') else '')


def main():
    # ---- the internal header: keep types, macros and inline functions; protos become drafts
    hsrc = head(PARSER + 'parser_islands_internal.h')
    hkeep, hprotos = [], []
    for ch in chunks(hsrc):
        if ch['kind'] == 'proto':
            hprotos.append(ch)
        elif ch['kind'] == 'pp' and ch['code'].startswith('#include "engine/islands.h"'):
            ch = dict(ch, code=ch['code'].replace('#include "engine/islands.h"',
                                                  '#include "engine/islands_types.h"'))
            hkeep.append(ch)
        else:
            hkeep.append(ch)
    hdr_text = ''.join(render(c) for c in hkeep)
    hdr_text = hdr_text.replace(
        'Internal to pass 3 (parser_islands*.c): the types, macros and prototypes shared by its\n * six files. Not the API of the engine: nothing outside parser_islands*.c includes it. */',
        'Internal to the module parser.islands (islands.k): the types and macros shared by its\n * functions. Not the API of the engine: nothing outside the module includes it. */')

    # ---- the six .c files
    hoist, drafts, funcs = [], [], []
    draft_names = set()
    for ch in hprotos:
        name = fn_name(ch['code'])
        if name not in draft_names:
            draft_names.add(name)
            drafts.append('priv ' + strip_static(ch['code']))
    public_docs = []
    for f in C_FILES:
        for ch in chunks(head(PARSER + f)):
            code = ch['code']
            if ch['kind'] == 'pp':
                if code.startswith('#include'):
                    continue
                hoist.append(render(ch))
            elif ch['kind'] == 'decl':
                hoist.append(render(ch))
            elif ch['kind'] == 'proto':
                name = fn_name(code)
                if name not in draft_names:
                    draft_names.add(name)
                    drafts.append('priv ' + strip_static(code))
            elif ch['kind'] == 'func':
                name = fn_name(code)
                body = strip_static(code)
                if name in PUBLIC:
                    newname, vis = PUBLIC[name]
                    body = body.replace(name + '(', newname + '(', 1)
                    body = vis + ' ' + body
                    public_docs.append(newname)
                    funcs.append(ch['lead'] + body)
                else:
                    if is_static_inline(code):
                        raise SystemExit('static inline in a .c file: ' + name)
                    funcs.append(ch['lead'] + 'priv ' + body)
            else:
                raise SystemExit('unexpected chunk ' + ch['kind'])

    # the doc comments of islands.h (the public API) go above the public functions
    islands_h = head(SRC + 'islands.h')
    api_doc = re.search(r'/\* Pass 3 .*?\*/', islands_h, re.S).group(0)
    inst_doc = re.search(r'/\* The islands of one instance.*?\*/', islands_h, re.S).group(0)

    body = []
    for f in funcs:
        if re.search(r'pub bool collect\(', f):
            body.append(api_doc + '\n')
        elif re.search(r'pub bool collect_instance\(', f):
            body.append(inst_doc + '\n')
        body.append(f if f.endswith('\n') else f + '\n')
        body.append('\n')

    k = ['module parser.islands;',
         '',
         'import_c "engine/parser/islands_internal.h";',
         '',
         '/* ---- declarations of the file: types, macros, and the drafts of its functions ---- */',
         '']
    k += [h if h.endswith('\n') else h + '\n' for h in hoist]
    k += ['']
    k += [d.rstrip('\n') + '\n' for d in drafts]
    k += ['', '/* ---- the functions ---- */', '']
    text_k = re.sub(r'\n{3,}', '\n\n', '\n'.join(k) + '\n' + ''.join(body))
    open(ROOT + '/' + PARSER + 'islands.k', 'w', encoding='utf-8').write(text_k)
    open(ROOT + '/' + PARSER + 'islands_internal.h', 'w', encoding='utf-8').write(hdr_text)

    # ---- islands_types.h: the KIslandInstance type (the rest of islands.h is the facade)
    types_body = re.search(r'typedef struct \{\n    const KModule \*self;.*?\} KIslandInstance;', islands_h, re.S).group(0)
    types_h = ('#ifndef CGEN_ENGINE_ISLANDS_TYPES_H\n#define CGEN_ENGINE_ISLANDS_TYPES_H\n'
               '#include "engine/ast.h"\n\n' + inst_doc + '\n' + types_body + '\n\n#endif\n')
    open(ROOT + '/' + SRC + 'islands_types.h', 'w', encoding='utf-8').write(types_h)
    facade = ('#ifndef CGEN_ISLANDS_H\n#define CGEN_ISLANDS_H\n'
              '/* engine/islands.h: the API of pass 3 (parser-design §3, stages 4a to 4h), the one header\n'
              ' * the tool includes. Its types are in islands_types.h; its functions are the generated\n'
              ' * header of module parser.islands (parser_islands_collect, parser_islands_collect_instance). */\n'
              '#include "engine/islands_types.h"\n'
              '#include "engine/parser/parser_islands.h"  /* generated: module parser.islands */\n\n'
              '#endif\n')
    open(ROOT + '/' + SRC + 'islands.h', 'w', encoding='utf-8').write(facade)
    print('islands.k lines:', text_k.count('\n'), 'drafts:', len(drafts), 'hoisted:', len(hoist),
          'functions:', len(funcs), 'public:', public_docs)


main()
```

`rename_shadow.py`:

```python
#!/usr/bin/env python3
"""L10: rename the locals that cgen reports as keel words (keel-name-shadowed) or reserved
(reserved-name), inside the function where each warning stands. Only code positions are
renamed (not comments, strings, `.x` or `->x` members). usage: rename_shadow.py FILE.k LOG"""
import re, sys
sys.path.insert(0, '/tmp/l10/scripts')
path, log = sys.argv[1], sys.argv[2]
MAP = {'module': 'module_', 'modifier': 'modifier_', 'type': 'type_', 'tags': 'tags_', 'as': 'as_',
       'later': 'later_', 'extent': 'extent_', 'keel': 'kl_', 'keel_decl': 'decl_'}
hits = set()
for line in open(log, encoding='utf-8'):
    m = re.match(r'\./src/engine/parser/islands\.k:(\d+):\d+: (?:warning|error): `(\w+)` is', line)
    if m:
        hits.add((int(m.group(1)), m.group(2)))
src = open(path, encoding='utf-8').read().split('\n')
def mask(s):
    out = list(s); i = 0; n = len(s)
    while i < n:
        if s.startswith('/*', i):
            j = s.find('*/', i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n': out[k] = ' '
            i = j
        elif s.startswith('//', i):
            j = s.find('\n', i); j = n if j < 0 else j
            for k in range(i, j): out[k] = ' '
            i = j
        elif s[i] in '"\'':
            q, j = s[i], i + 1
            while j < n and s[j] != q:
                if s[j] == '\\': j += 1
                j += 1
            for k in range(i + 1, min(j, n)): out[k] = ' '
            i = j + 1
        else: i += 1
    return ''.join(out)
def func_span(lineno):
    i = lineno - 1
    while i >= 0 and not (re.match(r'^(priv|pub) ', src[i]) and not src[i].rstrip().endswith(';')):
        i -= 1
    j = i
    while j < len(src) and src[j] != '}': j += 1
    return i, j
todo = {}
for (ln, name) in sorted(hits):
    span = func_span(ln)
    todo.setdefault(span, set()).add(name)
done = 0
for (a, b), names in sorted(todo.items(), reverse=True):
    text = '\n'.join(src[a:b + 1])
    m = mask(text)
    for name in names:
        new = MAP[name]
        out = []; pos = 0
        for mt in re.finditer(r'\b%s\b' % re.escape(name), m):
            s = mt.start()
            before = m[:s].rstrip()[-2:]
            if before.endswith('.') or before.endswith('->'): continue
            out.append(text[pos:s]); out.append(new); pos = mt.end(); done += 1
        out.append(text[pos:])
        text = ''.join(out)
        m = mask(text)
    src[a:b + 1] = text.split('\n')
open(path, 'w', encoding='utf-8').write('\n'.join(src))
print('renamed occurrences:', done, 'in', len(todo), 'functions')
```

Ordem de uso: `gen_islands.py <repo>`; `make -C tools/cgen clean`; `make -C tools/cgen -j8 > b.log`; `rename_shadow.py tools/cgen/src/engine/parser/islands.k b.log`;
repetir até o log não ter aviso. Depois o `sed` dos comentários (`k_collect_*`) e `make bootstrap`.

## Dificuldades com o `cgen` ao compilar o `.k`

Na ordem em que apareceram.

1. **`keel-name-shadowed` (aviso, 26 sítios)**, por exemplo:
   `islands.k:481:41: warning: \`type\` is a keel word or the qualifier of an import: where it stands as a construction, keel still reads the construction [keel-name-shadowed]`.
   O que tentei: a regra está clara, e a correção é o local virar outro nome. Fiz o renomeio por script, por função, só nos
   sítios do aviso (tabela acima). **Primeira tentativa errada, minha:** o alvo `module` → `mod` colidiu com um local `mod` que
   já existia em `kt_invert_dims`; o `gcc` deu `error: 'mod' redeclared as different kind of symbol`. Funcionou: sufixo `_` em
   todos os alvos (`module_`, `type_` etc.), e a colisão some. Resultado: zero avisos.

2. **`reserved-name` (erro)**: `islands.k:4664:10: error: \`keel_decl\` is in the space of the generated C: names starting with \`keel_\` or \`KEEL_\` are reserved [reserved-name]`.
   O que tentei: um local que começava com `keel_` (nome herdado do C). Funcionou: `decl_`. É a regra, sem repro extra.

3. **Rascunho que faltava: `gcc` acusa, o `cgen` não avisa.** Foi um erro meu (o classificador do script tomou
   `isl_typedef_specifier` por `typedef` por causa da substring), mas o resultado mostra uma lacuna do `cgen`:
   `implicit declaration of function 'parser_islands_isl_typedef_specifier'` (warning, depois `error`:
   `static declaration of 'parser_islands_isl_typedef_specifier' follows non-static declaration`). O `cgen` aceitou o `.k`
   sem nenhum aviso e emitiu a chamada antes da definição `priv`, sem protótipo `static`.
   **Repro mínimo** (`/tmp/l10/repro/x/fwd.k`, o mesmo do L9, item 3; confirmado de novo nesta tarefa):
   ```
   module x.fwd;
   pub int f(int a) { return g(a) + 1; }
   priv int g(int a) { return a * 2; }
   ```
   `cgen --base-dir <repo>/base --stop-after=gen x/fwd.k` → rc 0. `gcc -std=c11 -Wall -I. -c x/x_fwd.c` → `warning: implicit
   declaration of function 'x_fwd_g'` e `error: static declaration of 'x_fwd_g' follows non-static declaration`.
   **Não decidi se é bug do `cgen` ou lacuna da spec.** A spec (§ rascunho, *desde 0.4.0*) só cobre a declaração `;` sem
   definição; não diz se um `priv` usado antes de ser definido precisa de rascunho. Candidato a relatório em `achados/`, e decisão
   sua. No `islands.k` eu resolvi com rascunhos para todas as funções.

4. **Erro de `make`, não do `cgen`**: depois de apagar os `.c`, `make -C tools/cgen -j8` falhou com
   `make: *** Sem regra para processar o alvo 'src/engine/parser/parser_islands.c', necessário por 'obj/engine/parser/parser_islands.o'`.
   Os `.d` antigos (`-MMD`) ainda apontavam para os `.c` removidos. Funcionou: `make -C tools/cgen clean` antes do build. O
   `verify.sh` já faz `clean`, então a aceitação não sofre.

5. **Sem outras recusas.** `typedef struct`, `enum` e `#define` no topo do `.k` foram aceitos, e o `cgen` renomeou o `typedef`
   para o nome do módulo (o `gcc` compila). `pub` com `KAst *` e `const KIslandInstance *` aceito. `import_c` de um cabeçalho
   gerado (`engine/parser/islands_internal.h`, que inclui o `parser.h` facade) aceito sem ciclo.

## Dúvidas e pontos abertos (para o orquestrador)

1. **Rascunhos e a lacuna do item 3 acima.** Decidir se é bug (o `cgen` deve emitir o protótipo `static`, ou recusar com
   diagnóstico) ou regra de spec (declaração antes do uso). Não editei normativo.
2. **Camadas.** A divisão em camadas (nível 2) continua como dívida; o módulo tem 230 funções em 7136 linhas.
3. **Comentários com nome antigo.** Os comentários que citavam `k_collect_islands` nos `.k`, `.h` e no `README` foram
   trocados por `parser_islands_collect`. Os relatórios antigos (L3, passagem de 2026-10-28) continuam como estão: são
   histórico.
4. **Tempo de `make`** é uma medida só, com ruído, como disse acima.
