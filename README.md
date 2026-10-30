# Gerador de Cenas 2D: TAD Primitive e TAD VectorScene

Projeto prático nº 1 da unidade curricular **Algoritmos e Estruturas de Dados** (2026/2027, 1º semestre), Licenciatura em Engenharia de Computadores e Informática (LECI), **Universidade de Aveiro**.

**Autores:** [Nome A] ([nº mec.]) e [Nome B] ([nº mec.])

## Descrição

Biblioteca em C para criar, manipular e renderizar cenas vetoriais 2D compostas por formas geométricas heterogéneas (círculos, retângulos, segmentos de reta e polígonos), com suporte para transparência (alpha blending) e camadas de profundidade (z-index).

O projeto tem duas componentes:

1. **Implementação de dois Tipos Abstratos de Dados:**
   - `Primitive`: união etiquetada (*tagged union*) com a geometria de cada forma, AABB com cálculo preguiçoso e array dinâmico de vértices para polígonos.
   - `VectorScene`: coleção dinâmica de primitivas, ordenação por profundidade, seleção espacial (*picking*) e rasterização para PPM com o algoritmo do pintor.
2. **Análise experimental e formal de eficiência:**
   - Ordenação por z-index: Insertion Sort, O(N²), vs. Merge Sort, O(N log N), com contagem exata de comparações e movimentos.
   - Seleção espacial: verificação exata em todas as primitivas vs. duas fases (AABB + teste exato).

## Funcionalidades

- Primitivas: círculo, retângulo, segmento e polígono com número arbitrário de vértices
- Transformações: translação e escala
- Transparência por mistura linear de cores (alpha blending)
- Ordenação por camadas, com contadores instrumentados (`SortStats`)
- Picking em duas fases, com contadores instrumentados (`PickStats`)
- Leitura e escrita de cenas em formato de texto (`.vsc`)
- Renderização para imagem PPM (P6)
- Gestão de memória validada com Valgrind (sem fugas)

## Estrutura do projeto

| Ficheiro | Descrição |
|---|---|
| `primitive.h`, `primitive_internal.h` | Interface e estrutura interna do TAD Primitive |
| `primitive.c` | Implementação do TAD Primitive |
| `vector_scene.h` | Interface do TAD VectorScene |
| `vector_scene.c` | Implementação do TAD VectorScene |
| `unit_tests.c` | Testes unitários |
| `demo_app.c` | Aplicação de demonstração |
| `Makefile` | Compilação, testes e verificação de memória |
| `art_group_XX_YY.vsc` | Composição artística do grupo |

> Os ficheiros de interface (`.h`), o `demo_app.c` e o esqueleto inicial dos testes foram fornecidos pelo corpo docente.

## Compilação e utilização

Requisitos: `gcc` (C17), `make` e, opcionalmente, `valgrind`.

```bash
make              # compila unit_tests e demo_app
make test         # corre todos os testes unitários
make test-fase3   # corre apenas os testes de uma fase (1 a 5)
make demo         # corre a aplicação de demonstração
make memcheck     # corre os testes sob o Valgrind
make clean        # remove binários e ficheiros gerados
```

O código compila com `-Wall -Wextra -Wpedantic -std=c17` sem avisos.

## Formato `.vsc`

Ficheiro de texto em que cada linha descreve um elemento. A origem (0,0) é o canto superior esquerdo e o eixo y cresce para baixo.

```
SCENE largura altura R G B
CIRC  id z R G B alpha cx cy raio
RECT  id z R G B alpha x y largura altura
SEG   id z R G B alpha x1 y1 x2 y2
POLY  id z R G B alpha n x1 y1 ... xn yn
```

## Composição artística

[Inserir aqui a imagem final, em PNG, e uma ou duas frases sobre a cena.]

## Resultados

[Preencher no fim, só com dados obtidos das execuções reais: tabela ou gráfico de comparações e tempos da ordenação, e rácios do picking.]

## Declaração de utilização de IA

Foram usadas ferramentas de IA generativa para [explicação de conceitos, interpretação de erros do compilador e do Valgrind, geração de ficheiros de teste, revisão do relatório]. O detalhe encontra-se no relatório, na secção "Declaração de Utilização de Ferramentas de IA".

## Licença e utilização

Projeto académico. Os ficheiros fornecidos pelos docentes pertencem à Universidade de Aveiro. Não reutilizar para submissão noutras edições da unidade curricular.