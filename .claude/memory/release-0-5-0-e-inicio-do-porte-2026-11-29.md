---
name: release-0-5-0-e-inicio-do-porte-2026-11-29
description: "keel 0.5.0 publicada, instalada e validada; limpeza do código antes do porte do cgen"
---

# 0.5.0 publicada e validada

- A versão estável saiu em 2026-11-29. A tag anotada `v0.5.0` aponta para o merge
  `54e20980` em `master`, que integra a estabilização da branch `0.5.0` e
  preserva o histórico da `v0.4.3`. O [GitHub Release](https://github.com/andrecavalcantebr/keel/releases/tag/v0.5.0)
  contém o tarball e o SHA-256.
- O pacote publicado está em `~/Apps/keel-0.5.0`. O link `~/.local/bin/cgen`
  aponta para o binário dessa instalação, que reporta `cgen 0.5.0` e
  `commit v0.5.0`. O checksum e o repro de `coll.map` com chave `strview`
  foram verificados com a instalação.
- A suíte completa e o pre-push passaram (200 verificações do golden e 45 de
  documentação). Nos testes ao fechar os repros, `coll` passou 81/81 e
  `str`, 38/38. Depois de publicada a versão, André confirmou que ela
  passou nos dois subprojetos. Os dois repros originais do `xprk` passaram
  em C11 e C23 durante a validação, e o projeto compilou com o cgen corrigido.

## O que entrou

- `f36d28d7` corrige as chamadas comuns a uma função chamada `match` e
  conserva a construção homônima e o aviso `keel-name-shadowed`.
- `02b453d9` registra a decisão de André: função de módulo com `static`
  sem visibilidade explícita continua privada e recebe o **aviso**
  `static-without-visibility`. A orientação é escrever `priv` ou, para
  exportar, `pub` sem `static`. O cabeçalho fica sem o protótipo interno.
- `47c87011` resolve os quatro achados restantes da `keel_libs`: `strview`
  como argumento de instância, inclusive em `coll.map`, escolha da instância
  pelo alvo em chamadas com parâmetro `array` e `dim`, declaração e
  acessores de `extent` com coluna genérica, grafia de `i32` no `coll.sort`.
  A regressão `test/cgen/cli/generic_library_repros.sh` cobre os quatro.
  No repro original de array, `values` e o binder `n` (`keel__n` em C)
  ficam sem uso. A regressão usa os dois e passa com `-Werror` nos dois perfis.
- O `walk` sobre `strview` segue a cadeia de nomes de `typedef` na
  `0.5.0`. O backport da `0.4.3` cobria a colisão módulo/tipo e o include
  do golden 100. O lançamento seguinte incorporou as demais correções.

## Próxima sessão

André definiu a sequência: **limpeza e organização do código, depois início do
processo cgen-em-keel**. O trabalho seguinte parte da branch `0.6.0` criada
sobre `v0.5.0`. `ROADMAP.md` §5 e `design/cgen-em-keel.md` registram a
varredura antes do porte, a troca do bootstrap para a base real e os primeiros
módulos de léxico e diagnóstico. Usar os oráculos existentes para preservar a
emissão em C11 e C23. A limpeza e o porte ainda não começaram.
