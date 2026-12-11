<!--
   FILE: cgen-defer-apos-baixa.md
   DESC: `defer` após a baixa das construções
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# `defer` após a baixa das construções

**Estado em 2026-12-03, branch `0.6.0`.** Documento de implementação da fase de
limpeza do cgen em C. O contrato está em
[`keel-c-backend.md` §5.5.1](../keel-c-backend.md#551-defer-é-a-última-passagem-de-fluxo);
este texto descreve o código e o trabalho que falta, sem criar regra de linguagem.

## Estado atual

O commit `6e0cd0ec` corrigiu a omissão de cleanup quando `win` ou `fail`
saía de um worker com `defer`, mas fez `defer.c` reconhecer essas palavras.
O commit `6a6a0b45` retirou a exceção: `parallel.c` baixa a saída para um
`goto` C e anota na edição o bloco de destino. `match.c` faz o mesmo com o
`break` de braço. `emit.c` chama o analisador de `defer` depois dos demais,
e `k_em_lowered_exit` entrega a ele uma saída classificada como `return`,
`break`, `continue` ou `goto`. Um `return` escrito depois de `else` continua
sendo reconhecido como `return`; a baixa de `else` produz o `if` que o
condiciona.

Essa etapa corrige os caminhos exercitados sem ensinar `win` ou `fail` ao
gestor de cleanup. A representação intermediária, porém, ainda é uma lista
de `Edit` por linha. `flow_exit` e `flow_target` descrevem o `goto` gerado,
enquanto as demais saídas e os blocos continuam sendo lidos dos tokens do
`.k`. `lines.c` só aplica as edições depois. Portanto, a ordem de chamada
dos analisadores já acompanha a ordem semântica do backend, mas ainda não
há duas passagens sobre uma AST de tokens C expandida.

| Etapa | Onde está hoje | Dado entregue a `defer` |
| --- | --- | --- |
| Baixa de `win`/`fail` | `parallel.c` | Edição com `goto` e destino estrutural |
| Baixa de `break` de braço | `match.c` | Edição com `goto` e destino estrutural |
| Baixa de `else` | `else.c` | Edição do `if`; o `return` da cauda permanece na origem |
| Cleanup | `defer.c`, `defer_scope.c` | Saída classificada e tokens `.k` para escopo e corpo |
| Texto e linhas | `lines.c`, `writer.c` | Edições ordenadas, aplicadas por linha |

## Invariante pretendida

Pelo backend §5.5.1, toda construção que termina escopo baixa primeiro para
um dos terminadores C. Só então `defer` percorre `return`, `break`,
`continue`, `goto` e fim natural de bloco. Ele decide quais registros estão
pendentes pelo escopo e pelo destino da saída, sem consultar a construção
que a originou. A baixa preserva a linha do `.k` e marca os tokens gerados;
os diagnósticos sobre o texto do usuário continuam referidos à origem.

O exemplo decisivo é um `defer` dentro de `parallel`: `win;` e `fail;`
baixam para `goto keel__end<N>;`. Esse `goto` deve receber o mesmo cleanup
que um `goto` C que deixa o mesmo bloco. Um `return` na cauda de `else` deve
seguir a mesma regra de `return`, inclusive quando a biblioteca que fornece
`else` muda.

## Representação intermediária

O próximo recorte deve dar ao emissor um fluxo de tokens ou operações C
posicionadas para o corpo da função, produzido pela baixa antes da análise de
`defer`. Cada terminador precisa expor sua espécie, posição de origem, marca
de gerado quando couber e destino estrutural. As chaves e os rótulos gerados
também precisam participar do mapa de escopos: apenas anotar o `goto` em
`Edit` preserva a solução transitória, mas não permite ao `defer` percorrer
integralmente o corpo expandido.

A unidade de transformação deve ser o corpo da função, não uma linha isolada:
uma saída pode atravessar blocos e a limpeza pode ganhar linhas próprias com
`#line` da instrução original. O texto C deve ser montado depois da decisão
de cleanup. A estrutura não deve impor um limite fixo novo de saídas por
função; o cgen atual não tem esse teto.

## Caminho até as duas passagens

1. Definir o fluxo intermediário e o mapa entre tokens gerados, tokens de
   origem, blocos e linhas. Preservar o texto necessário aos diagnósticos
   anteriores à baixa.
2. Fazer `parallel`, `match`, `else` e as demais construções de fluxo
   contribuírem para esse fluxo. Nesta etapa, nenhum deles emite cleanup.
3. Fazer `defer` registrar seus corpos na representação expandida e percorrer
   apenas os cinco terminadores C. Remover `flow_exit` e `flow_target` de
   `Edit` quando deixarem de ser necessários.
4. Aplicar as edições de texto e escrever `#line` a partir das posições
   preservadas. Comparar os resultados C11 e C23 com os golden autorais.

Cada recorte precisa manter a semântica e a ordem de avaliação dos retornos,
o cleanup na saída natural e a distinção entre `break` de braço e de laço
aninhado. O tratamento de `return` em worker continua sendo verificado antes
da baixa, sobre o que o usuário escreveu.

## Verificações

O oráculo manual [`jump_targets.sh`](../test/cgen/cli/jump_targets.sh) executa
em C11 e C23: `break` de laço sem chaves, `break` de braço de `match`, `win`,
`fail` e `else return` com cleanup pendente. O `golden/run.sh` cobre a forma
emitida e as linhas dos casos de `defer`, `match`, `parallel` e `else`.
Após `6a6a0b45`, passaram `test/run.sh gen` (110 verificações), essas quatro
fatias golden (12, 14, 20 e 10) e `make -C tools/cgen asan`.

Para concluir a migração da representação, o oráculo deve acrescentar um
caso em que uma saída gerada atravessa mais de um escopo com registros de
`defer`, além de verificar linha de origem e ordem dos corpos no C emitido.
O oráculo esperado deve ser escrito à mão nos dois perfis, como exige
[`golden/README.md`](../golden/README.md).
