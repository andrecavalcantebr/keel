<!--
   FILE: N-tempo-de-geracao.md
   DESC: achado N, o tempo de geração cresce mais que o tamanho do módulo
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: CC BY-SA 4.0
-->

# N. O tempo de geração cresce mais que o tamanho do módulo

**Situação:** aberto; adiado até um caso real reclamar ([ROADMAP](../ROADMAP.md), §5).
**Origem:** auditoria de limites, 2026-11-23. **Medido de novo:** 2026-12-25,
`4c01207a`, release (`-O2`), Ryzen 7 5825U.

| Entrada | Tempo |
| :-- | --: |
| 1 000 funções de uma linha | 0,19 s |
| 2 000 funções | 0,45 s |
| 4 000 funções | 1,31 s |
| `parser/islands.k` do cgen (7 149 linhas) | 2,8 s, dos quais 1,2 s até o fim do parse |

Em novembro, num build de desenvolvimento, 4 000 funções levavam 6,9 s; a 0.4.1
tirou as buscas quadráticas do emissor. O que se sabe que resta é a tabela de
símbolos linear (`k_symtab_lookup`, parser-design §2.1).

**A decidir.** O `islands.k` é um caso real, do próprio cgen. O índice por dispersão
está previsto junto com a decisão D5 do plano do porte. Antes, perfilar: não se
sabe quanto dos 2,8 s é da tabela.
