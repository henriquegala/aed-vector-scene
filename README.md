# 2D Vector Scene Engine (`Primitive` & `VectorScene` ADTs)

Motor vetorial 2D desenvolvido em **C17** no âmbito da unidade curricular de **Algoritmos e Estruturas de Dados (AED)** — **LECI, DETI, Universidade de Aveiro (2026/2027)**.

O projeto implementa dois Tipos Abstratos de Dados encapsulados (`Primitive` e `VectorScene`) com suporte para formas geométricas heterogéneas, avaliação preguiçosa de caixas delimitadoras (*Lazy AABB*), ordenação por profundidade (*Algoritmo do Pintor*), seleção espacial em duas fases (*Two-Phase Picking*), mistura de cores com transparência (*Alpha Blending*) e rasterização para imagem PPM (P6).

---

## Autores

* **Henrique Gala** (N.º 131898) — TAD `Primitive`, testes unitários (Fases 1–3), análise de *Picking*, composição artística e relatório (Secções 1, 3 e 4).
* **Tomás Marques** (N.º 132163) — TAD `VectorScene`, algoritmos de ordenação, revisão cruzada, análise de ordenação e relatório (Secções 2 e 5).

---

## Arquitetura e Decisões Técnicas

### TAD `Primitive` (`primitive.h`, `primitive_internal.h`, `primitive.c`)
* **Encapsulamento:** *Opaque handle* em `primitive.h` com representação concreta isolada em `primitive_internal.h`.
* **Tagged Union:** `struct _Primitive` combina metadados comuns (`id`, `type`, `color`, `alpha`, `z_index`, `aabb`, `is_aabb_dirty`) com uma `union` discriminada por `PrimitiveType` (`PRIM_CIRCLE`, `PRIM_RECTANGLE`, `PRIM_SEGMENT`, `PRIM_POLYGON`).
* **Array Dinâmico de Vértices:** Alocação dinâmica exclusiva para polígonos (`INITIAL_POLYGON_CAPACITY = 4`, crescimento $2\times$ com `realloc` seguro via ponteiro temporário).
* **Lazy AABB:** Transformações (`translate`, `scale`, manipulação de vértices) invalidam a caixa em $O(1)$ (`is_aabb_dirty = true`), diferindo o recálculo até à consulta em `primitive_get_aabb`. Segmentos aplicam `SEGMENT_TOLERANCE = 2.0` de forma simétrica entre *Broad-phase* e *Narrow-phase*; polígonos vazios utilizam AABB invertida.

### TAD `VectorScene` (`vector_scene.h`, `vector_scene.c`)
* **Posse de Memória (*Ownership*):** A cena gere um *array* dinâmico `Primitive**` (`INITIAL_SCENE_CAPACITY = 8`, fator $2\times$), assumindo a posse das primitivas adicionadas com sucesso e libertando-as em cascata em `vector_scene_destroy` ou `vector_scene_remove_primitive` (com *shift* à esquerda).
* **Invariante `is_sorted` & `const`-correctness:** Rastreia se o *array* está ordenado por `z_index` crescente. `vector_scene_render` preserva o contrato `const VectorScene*`, ordenando apenas uma cópia temporária dos ponteiros quando `!is_sorted`.
* **Ordenação e Picking:**
  * `vector_scene_sort_by_z`: compara **Insertion Sort** ($O(N^2)$ no pior caso, $\Omega(N)$ adaptativo no melhor caso) e **Merge Sort** ($\Theta(N \log N)$ estável em todos os casos) instrumentados via `SortStats`.
  * `vector_scene_pick_top_primitive`: compara pesquisa direta vs. filtragem em duas fases (**Broad-phase** AABB $\rightarrow$ **Narrow-phase** exata) instrumentada via `PickStats`.

---

## Compilação, Testes e Valgrind

### 1. Compilar e executar a suite de testes e demo (`Makefile` oficial)
```bash
# Compilar unit_tests e demo_app (-Wall -Wextra -Wpedantic -std=c17 -g -O2)
make clean && make

# Executar os 166 testes unitários (Fases 1 a 5)
make test

# Verificar ausência total de fugas de memória e erros com Valgrind
make memcheck

# Executar a aplicação de demonstração (gera created_scene.* e modified_scene.*)
make demo
```

### 2. Executar os benchmarks experimentais (`bench.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -g -O2 bench.c primitive.c vector_scene.c -o bench -lm
./bench          # Executa Picking e Ordenação (gera picking_results.csv e sorting_results.csv)
./bench picking  # Apenas Picking (M = 1000 cliques, N = 100..100.000, esparsa vs. densa)
./bench sorting  # Apenas Ordenação (N = 100..100.000, ordenada / inversa / aleatória)
```

### 3. Renderizar uma cena `.vsc` (`render.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -O2 render.c primitive.c vector_scene.c -o render -lm
./render art/art_group_XX_YY.vsc art/art_group_XX_YY.ppm
```

---

## Resultados Experimentais em Destaque

* **Testes & Memória:** `166/166` testes unitários aprovados; Valgrind limpo (`0 errors`, `2,077 allocs, 2,077 frees`, `0 bytes in use at exit`).
* **Ordenação ($N = 100\,000$, mediana de 5 execuções, `-O2`):**
  * Pior caso (inversa): `6.553 s` (Insertion) vs. `0.00345 s` (Merge) — *speedup* de **$1\,901\times$**.
  * Caso médio (aleatória): `3.185 s` (Insertion) vs. `0.00843 s` (Merge) — *speedup* de **$378\times$**.
  * Melhor caso (ordenada): Insertion Sort adaptativo conclui com $N - 1$ comparações e $0$ movimentos (`0.000137 s`).
* **Picking ($M = 1000$ cliques, $N = 100\,000$):**
  * Cena esparsa: redução dos testes geométricos exatos de `97,762.78/clique` para `0.07/clique` (**rácio $> 1{,}45 \times 10^6$**, *speedup* temporal de **$2{,}60\times$**).
  * Cena densa: redução de `18,617.37/clique` para `98.04/clique` (**rácio $189{,}90\times$**, *speedup* temporal de **$2{,}78\times$**).

---

## Composição Artística

![Composição Artística - Pikachu Noturno](art/art_group_131898_132163.ppm)

Cena vetorial original (`600x500` px) definida em `art/art_group_XX_YY.vsc` com **39 primitivas** (`17 CIRC`, `1 RECT`, `13 POLY` com 3 a 7 vértices, `8 SEG`), camadas `z_index` de `1` a `25` e múltiplos níveis de transparência (*Alpha Blending*).

---

## Integridade Académica e Transparência no Uso de IA

Em conformidade com as regras de utilização condicionada de IA da unidade curricular (AED — DETI/UA), declaramos de forma transparente o apoio tecnológico utilizado ao longo do projeto:

* **Claude Sonnet 5.5 (Anthropic):** apoio na planificação inicial e divisão de tarefas; esclarecimento de conceitos (*tagged union*, `realloc`, Valgrind, Git); revisão de `primitive.c`, dos testes unitários e análise estática de `bench.c`; revisão final de gramática, coerência e formatação do relatório em LaTeX.
* **Google Gemini (`Flash 3.8`, `Pro Preview 3.1` e `4 Hydrogen`):**
  * `primitive.c`: desenvolvido integralmente por Henrique Gala; usado como apoio conceptual, revisão e sugestões pontuais de robustez.
  * `vector_scene.c`: desenvolvido por Tomás Marques; auditado com apoio de IA para deteção de erros lógicos, conformidade `const`, invariante `is_sorted`, fugas de memória e correção do *parser* `POLY` em `vector_scene_load_text`.
  * `unit_tests.c`: base dos docentes + casos de teste das Fases 1–3 do grupo + sugestões de casos complementares para as Fases 4–5.
  * `bench.c`, `render.c`, *script* Python dos gráficos e esqueleto inicial de `art_group_XX_YY.vsc`: gerados com apoio da IA e posteriormente revistos, ajustados, compilados e executados pelos autores.
  * Relatório: revisão gramatical, clareza e estruturação em LaTeX.
* **Validação e Responsabilidade:** Todo o código entregue foi compilado com `-Wall -Wextra -Wpedantic -std=c17`, validado com os testes unitários e Valgrind (`make memcheck`), e todas as medições experimentais resultam de execuções reais realizadas pelos autores, que assumem integral responsabilidade técnica e intelectual pelo projeto.
```

---