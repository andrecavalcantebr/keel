<!--
   FILE: README.md
   DESC: Achados das bibliotecas
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Nov, 2026
   LICENSE: CC BY-SA 4.0
-->

# Achados das bibliotecas

Este documento não é normativo. É o canal dos achados que vêm das bibliotecas
que usam keel (`../hull`: `coll`, `str`, `matrix`, `tensor`) e dos usos locais do
próprio André. Quem abre uma issue no GitHub é quem está fora do repositório;
aqui ficam os casos locais, que não precisam passar por lá.

As bibliotecas são independentes de propósito (`ROADMAP.md`, §3). O que elas
trazem para este repositório é **relatório de bug**: o cgen travou, gerou C
errado, deu um diagnóstico enganoso, ou a spec disse uma coisa e fez outra. Não
trazem pedido de módulo nem de funcionalidade; isso é futuro e tem o caminho
do `ROADMAP.md`, §4.

## Quando um achado entra aqui

Só se reproduzir como **bug do cgen** ou **lacuna ou erro da spec**, com um
repro mínimo. Fica de fora, e permanece no repositório da biblioteca:

- documentação da biblioteca desatualizada em relação ao próprio manifesto;
- o que já é fronteira documentada da linguagem (limites de `implementation-limit`
  anunciados, o que a spec recusa de propósito);
- pedido de módulo ou de construção nova.

Um relato que **não** reproduz também vale registro, com o veredito
"não reproduzido" e a versão em que se tentou, porque impede que a mesma
hipótese seja investigada duas vezes.

## O que o relato leva

É o mesmo que os formulários de issue pedem (`.github/ISSUE_TEMPLATE/bug.yml`),
para que um relato local possa virar issue sem retrabalho:

1. **Versão:** a saída completa de `cgen --cgen-version`. Ela traz `commit`,
   `date` e `cc`, e é o que separa um build de desenvolvimento do lançamento.
2. **O `.k` mínimo** que reproduz, com os módulos que ele importa.
3. **O comando** completo (`cgen ...`).
4. **O esperado e o observado:** a saída do cgen, ou o erro do compilador C
   sobre o C gerado.
5. **Ambiente:** sistema e compilador C que compilou o gerado.

O relato mora no repositório da biblioteca (um `.md` com o repro ao lado, como
`coll/docs/achados/`). Aqui entra um arquivo curto por achado **aberto**
(`LETRA-assunto.md`), com o repro mínimo, e uma linha na tabela abaixo.

## O que acontece com um achado

Um achado confirmado vira **caso no `golden/`** (ou teste em `test/cgen/`)
**antes** do conserto, com o esperado escrito à mão, e só depois o cgen é
consertado (`AGENTS.md`, regras de trabalho). Se o conserto pede mudar um
normativo, vale a regra de sempre: discussão, texto proposto, "sim" do André, e
a marca *(desde X.Y.Z)* com a linha no `CHANGELOG.md`.

**Achado fechado sai desta pasta**, no commit do conserto: o arquivo e a linha são
apagados. Quem guarda a história é o `CHANGELOG.md`, o caso do golden ou o teste, e
o git. A próxima letra livre é **O**; letra usada não se repete.

## Abertos

| Achado | Tipo | Falta |
| :-- | :-- | :-- |
| [G](G-macro-de-recursos-tarde-demais.md): macro de teste de recursos sai tarde demais | emissor | estudo futuro |
| [H](H-tipo-e-conteiner-no-mesmo-modulo.md): tipo e contêiner dele por valor no mesmo módulo | C inválido, sem aviso | decisão |
| [I](I-buffer-const.md): verbos de leitura de `keel.buffer` e contêiner `const` | base | decisão |
| [J](J-tipo-c-com-modificador-qualificado.md): `unknown-argument-type` e a forma qualificada | C inválido, sem aviso | conserto |
| [K](K-construcao-sobre-campo.md): `x[i]` e `walk` sobre contêiner num campo | limite do emissor | conserto |
| [L](L-verbo-com-dois-modificadores.md): verbo que cita dois modificadores do módulo | C inválido, sem aviso | conserto |
| [M](M-cursor-de-modulo-especializado.md): cursor do `walk` em módulo especializado | diagnóstico ausente | conserto |
| [N](N-tempo-de-geracao.md): tempo de geração | desempenho | perfil |

## Recusados, adiados ou não reproduzidos

Ficam aqui para a mesma hipótese não ser investigada duas vezes.

| Origem | Relato | Veredito |
| :-- | :-- | :-- |
| `keel_coll`, 2026-11-14 | `slice const T` perde o `const` em módulo genérico | não reproduzido (0.1.2 e 0.2.0) |
| `keel_coll` A2, 2026-11-15 | o cgen emite toda função `inline` da instância, usada ou não | a instância sai por inteiro (backend); emissão sob demanda é funcionalidade |
| `keel_coll` A3, 2026-11-15 | módulo genérico companheiro não infere o tipo do argumento | o tipo vem do alvo (spec §4.4) |
| `keel_coll` A11, 2026-11-15 | `next` sem `NULL` e `partition` por passo em `keel.slice` | contrato da base |
| `keel_coll` B5, 2026-11-15 | o gcc não propaga `p->eq` através de `init` e `put` | é do gcc; causa em `keel_coll/docs/achados/comparador_conhecido/` |
| `keel_coll` B6, 2026-11-15 | comparador como parâmetro de instanciação (`by cmp`) | adiado; gatilho no `ROADMAP.md`, §4 |
| `keel_coll` D, 2026-11-15 | `always_inline` no C gerado, para o gcc | recusado; a linguagem fica flexível para alvos embarcados, sem heurística de um `cc` no C gerado |
| base, 2026-11-19 | `buffer.from(v, n)` com `v` um `array` leva `&` | é a spec (§5.3): `buffer.of(v)` ou `&v[0]` |
| `keel_libs`, 2026-11-25 | a gramática dá o 2º binder do `walk` como opcional, e o cgen recusa | é a spec (§4.7): a forma é lida para ser recusada por `walk-without-cursor` |
| `keel_libs`, 2026-12-10 | alias guardado em campo ou elemento, ou por função sem papéis, escapa do rastreio | limite assumido (spec §4.12, regra 20) |
| porte do cgen D, 2026-12-11 | `role-missing` num wrapper de função chamada `next` | os papéis vêm do protocolo, por nome e aridade (spec §5.1, regra 10); falta a dica no diagnóstico |

Os relatórios E01 a E05, a 3ª rodada da revisão de código e o registro completo até
2026-12-25 estão no git, no commit `48dfd8e9`.

