<!--
   FILE: cleanup-analyzers-2026-12-03.md
   DESC: Medição dos analisadores do emissor (2026-12-03)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# Medição dos analisadores do emissor (2026-12-03)

Medição antes de mudar o dispatcher de `engine/emit/emit.c`. Usei o binário de
desenvolvimento em `tools/cgen/cgen` da branch `0.6.0`, após `be79ea97` e antes
dos recortes desta medição, com `valgrind --tool=callgrind`. Os números abaixo são
instruções executadas (`Ir`), não tempo de parede. As porcentagens inclusivas
podem se sobrepor: um chamado de `k_em_node_edits` pode incluir um chamado de
`k_em_generic_out`.

| Fonte, perfil C23 | Ir total | `k_em_node_edits` inclusivo | Analisador ativo | `k_em_generic_out` inclusivo |
| --- | ---: | ---: | ---: | ---: |
| `033-debug-more/app/dbg.k` | 2.419.452.327 | 49,97% | `k_em_edits_defer`: 0,83% | 50,64% |
| `037-defer-forms/app/df.k` | 69.095.328 | 17,51% | `k_em_edits_defer`: 7,74% | 4,98% |
| `048-parallel-more/app/pm.k` | 2.165.868.429 | 50,88% | `k_em_edits_defer`: 0,67%; `k_em_edits_parallel`: 0,04% na varredura inicial e 0,06% nas linhas ativas | 52,58% |

Comando reproduzível, substituindo `CASE` e `SOURCE` por uma das linhas acima:

```sh
tmp=$(mktemp -d)
valgrind --tool=callgrind --callgrind-out-file="$tmp/profile" \
  tools/cgen/cgen -std=c23 --base-dir "$PWD/base" --stop-after=gen \
  -I "$PWD/golden/cases/CASE" --dest-dir "$tmp/gen" \
  "$PWD/golden/cases/CASE/SOURCE"
callgrind_annotate --inclusive=yes "$tmp/profile"
```

Para `033-debug-more`, acrescente `--main app.dbg`. A medição identifica o
custo dos analisadores efetivamente chamados; o despacho por linha não é o
principal custo nos dois casos de muitas instâncias. `k_em_generic_out`, que
classifica repetidamente declarações genéricas, merece recorte próprio antes de
trocar o dispatcher. `defer` é relevante no caso dedicado, por isso a análise
compartilhada dos blocos e destinos de salto foi tratada separadamente.

O fechamento estrutural de `match` e `parallel` passou a usar
`k_em_block_close`, já usado por `defer`. A análise de propriedade de `break`
em `match` continua especializada: ela reconhece corpos de laços sem chaves,
que `k_em_exit_target` não reconhece. Essa diferença impede substituição direta
das duas rotinas e exige um oráculo específico antes de qualquer fusão.

Os três destinos têm semânticas distintas. Em `defer`, `break`, `continue` e
`goto` localizam a abertura do escopo que o salto deixa, para determinar quais
limpezas executar. Em `match`, `break_owner` decide se um `break` pertence ao
braço ou a um laço/switch aninhado; o salto do braço vai para a etiqueta após
o `}` do match. Em `parallel`, `block_of` encontra o trabalhador que contém
`win`/`fail`; estes saltam para `keel__endM` após o fechamento desse bloco.

`KEmJump` agora representa a espécie e o destino estrutural. `defer_scope.c`
resolve `return`, `break`, `continue` e `goto`; para `break` dentro de `match`,
consulta o dono identificado por `match.c`, inclusive quando há laço sem
chaves. Tanto `defer` quanto `match` consomem essa resolução. Para `win`/`fail`,
o mesmo classificador chama o provedor de `parallel.c`, que executa `block_of`
uma vez e devolve a abertura do bloco, o ordinal da etiqueta e os dados do
controle necessários para a emissão. Assim os três consumidores recebem o
mesmo resultado sem confundir as semânticas.
Não há cache fixo por função: um limite de entradas novo recusaria fontes que
o emissor aceita hoje. O dispatcher não foi mudado, pois a medição aponta
antes para a repetição de `k_em_generic_out` nos casos de muitas instâncias.

Após a troca inicial do fechamento de blocos, antes da integração de
`KEmJump`, `048-parallel-more` mediu 2.166.933.855 `Ir`, com
`k_em_node_edits` em 50,88% e `k_em_generic_out` em 52,55% (inclusivos). O
binário dessa segunda medição também continha mudanças simultâneas de outros
recortes da limpeza; a diferença não é atribuída à troca do fechamento de
blocos. Depois da integração final de `KEmJump`, o oráculo manual
`test/cgen/cli/jump_targets.sh` passou em C11 e C23: preserva o `break` do laço
sem chaves, verifica o `break` do braço com limpeza pendente e exercita `win`
em trabalhador aninhado. `test/run.sh gen` passou com 110 verificações; as
fatias golden de parallel, match e defer passaram com 12, 14 e 20 casos,
respectivamente.

Uma medição final, no mesmo comando e com o binário após os recortes de
identidade, classificação, análise repetida e destinos de salto, deu:

| Fonte C23 | Ir total | `k_em_node_edits` inclusivo | `k_em_generic_out` inclusivo | `k_em_over_protocol` inclusivo |
| --- | ---: | ---: | ---: | ---: |
| `033-debug-more/app/dbg.k` | 1.882.643.253 | 851.102.996 (45,21%) | 805.679.846 (42,80%) | 450.487.849 (23,93%) |
| `048-parallel-more/app/pm.k` | 1.706.767.329 | 790.690.294 (46,33%) | 776.694.818 (45,51%) | 417.769.952 (24,48%) |

O total caiu 22,2% em 033 e 21,2% em 048 em relação à linha de base. Como
os recortes foram integrados no mesmo binário, essa diferença mede o conjunto,
não atribui o ganho a uma função isolada. `k_em_generic_out` ainda tem custo
alto; a nova busca de nome simples em `names.c` preserva o mesmo laço de
resolução e evita reler o token com o lexer em `k_em_over_protocol`.

Na conferência posterior, um worker com `defer` mostrou que `win` e `fail`
saltavam sem executar o cleanup, embora a linguagem §4.8, regra 15, o exija.
O oráculo manual passou a medir esse caso com um único worker e um contador:
falhou antes da correção e passou em C11 e C23 depois de `defer.c` incluir
essas duas saídas na varredura pelo `KEmJump`. Os números Callgrind acima são
anteriores a essa correção pequena; ela não recebeu medição separada.
