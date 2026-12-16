# 2D Vector Scene Engine (`Primitive` & `VectorScene` ADTs)

![Language](https://img.shields.io/badge/Language-C17-00599C?style=flat-square&logo=c&logoColor=white)
![Tests](https://img.shields.io/badge/Unit%20Tests-166%2F166%20Passed-2ea44f?style=flat-square)
![Valgrind](https://img.shields.io/badge/Valgrind-0%20Leaks%20%7C%200%20Errors-2ea44f?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)

Motor vetorial 2D desenvolvido em **C17** para a unidade curricular de **Algoritmos e Estruturas de Dados (AED)** — **LECI, Departamento de Eletrónica, Telecomunicações e Informática (DETI), Universidade de Aveiro (2026/2027)**.

Implementa os Tipos Abstratos de Dados encapsulados **`Primitive`** e **`VectorScene`** com suporte para formas geométricas heterogéneas, avaliação preguiçosa de caixas delimitadoras (*Lazy AABB*), ordenação por profundidade (*Painter's Algorithm*), seleção espacial em duas fases (*Two-Phase Picking*), transparência (*Alpha Blending*) e rasterização para formato PPM (P6).

📄 **Relatório Técnico Completo:** [`docs/P9N_131898_132163.pdf`](docs/P9N_131898_132163.pdf)

---

## Autores

* **Henrique Gala** (N.º 131898) — TAD `Primitive`, testes unitários (Fases 1–3), análise de *Picking*, composição artística e relatório (Secções 1, 3 e 4).
* **Tomás Marques** (N.º 132163) — TAD `VectorScene`, algoritmos de ordenação, revisão cruzada, análise de ordenação e relatório (Secções 2 e 5).

---

## Estrutura do Repositório

```text
.
├── primitive.h / primitive_internal.h / primitive.c   # TAD Primitive (Tagged Union + Lazy AABB)
├── vector_scene.h / vector_scene.c                    # TAD VectorScene (Coleção, Sort, Picking, Render, I/O)
├── unit_tests.c                                       # Suite de 166 testes unitários (Fases 1–5)
├── demo_app.c                                         # Aplicação demonstrativa fornecida
├── bench.c                                            # Benchmarks experimentais (Ordenação e Picking)
├── render_vsc.c                                       # Utilitário CLI para renderizar .vsc -> .ppm
├── scenes/
│   ├── art_group_131898_132163.vsc                    # Composição artística original (39 primitivas)
│   └── example_scene.vsc                              # Cena de exemplo
├── assets/
│   └── art_group_131898_132163.png                    # Renderização final da composição artística
├── docs/
│   └── P9N_131898_132163.pdf                          # Relatório final (análise formal e experimental)
├── Makefile
├── .clang-format
└── LICENSE
```

---

## Arquitetura e Decisões Técnicas

### TAD `Primitive`
* **Encapsulamento:** *Opaque handle* em `primitive.h` com representação interna isolada em `primitive_internal.h`.
* **Tagged Union:** `struct _Primitive` agrega metadados comuns (`id`, `type`, `color`, `alpha`, `z_index`, `aabb`, `is_aabb_dirty`) e uma `union geom` discriminada por `PrimitiveType` (`PRIM_CIRCLE`, `PRIM_RECTANGLE`, `PRIM_SEGMENT`, `PRIM_POLYGON`).
* **Array Dinâmico (Polígonos):** Alocação dinâmica exclusiva para `PRIM_POLYGON` (`INITIAL_POLYGON_CAPACITY = 4`, crescimento $2\times$ com `realloc` seguro via ponteiro temporário).
* **Lazy AABB:** Mutações geométricas invalidam a caixa em $O(1)$ (`is_aabb_dirty = true`), adiando o recálculo até à consulta. Segmentos partilham `SEGMENT_TOLERANCE = 2.0` entre *Broad-phase* e *Narrow-phase*; polígonos vazios usam AABB invertida.

### TAD `VectorScene`
* **Posse de Memória (*Ownership*):** Gere `Primitive** primitives` (`INITIAL_SCENE_CAPACITY = 8`, expansão $2\times$), assumindo posse das primitivas adicionadas com sucesso e libertando-as em cascata em `vector_scene_destroy` ou `vector_scene_remove_primitive` (com deslocamento à esquerda).
* **Invariante `is_sorted` & `const`-correctness:** Permite *early-exit* no *picking* quando a cena está ordenada e garante que `vector_scene_render` não muta `const VectorScene*` (ordenando uma cópia temporária apenas quando `!is_sorted`).
* **Algoritmos Instrumentados:**
  * **Ordenação (`SortStats`):** **Insertion Sort** ($\Theta(N)$ adaptativo no melhor caso; $\Theta(N^2)$ no médio/pior caso) vs. **Merge Sort** ($\Theta(N \log N)$ estável em todos os casos).
  * **Picking (`PickStats`):** Pesquisa direta vs. filtragem em duas fases (**Broad-phase** AABB $\rightarrow$ **Narrow-phase** exata).

---

## Compilação, Testes e Verificação de Memória

### 1. Compilar, Testar e Validar com Valgrind
```bash
# Compilar unit_tests e demo_app (-Wall -Wextra -Wpedantic -std=c17 -g -O2)
make clean && make

# Executar os 166 testes unitários (Fases 1 a 5)
make test

# Verificar gestão de memória com Valgrind (0 leaks, 0 errors)
make memcheck

# Executar a aplicação de demonstração
make demo
```

### 2. Executar Benchmarks (`bench.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -g -O2 bench.c primitive.c vector_scene.c -o bench -lm
./bench          # Executa Picking e Ordenação (gera picking_results.csv e sorting_results.csv)
./bench picking  # Apenas Picking (M = 1000 cliques, N = 100..100.000, esparsa vs. densa)
./bench sorting  # Apenas Ordenação (N = 100..100.000, ordenada / inversa / aleatória)
```

### 3. Renderizar Cenas `.vsc` (`render_vsc.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -O2 render_vsc.c primitive.c vector_scene.c -o render_vsc -lm
./render_vsc scenes/art_group_131898_132163.vsc art_group_131898_132163.ppm
```

---

## Principais Resultados Experimentais

*(Executado em Ubuntu 24.04 x86_64, AMD Ryzen 7 7730U, GCC 13.3.0 `-O2`, mediana de 5 execuções)*

| Experiência ($N = 100\,000$) | Estratégia Base | Estratégia Otimizada | Ganho / Rácio |
| :--- | :--- | :--- | :--- |
| **Ordenação (Inversa — Pior Caso)** | Insertion: `6.553 s` (`4.99995e9` comps) | Merge: `0.00345 s` (`815 024` comps) | **$1\,901\times$ *speedup*** |
| **Ordenação (Aleatória — Caso Médio)** | Insertion: `3.185 s` (`2.509e9` comps) | Merge: `0.00843 s` (`1.536e6` comps) | **$378\times$ *speedup*** |
| **Ordenação (Ordenada — Melhor Caso)** | Insertion: `0.000137 s` (`99 999` comps, `0` movs) | Merge: `0.00295 s` (`853 904` comps) | Insertion **$21\times$ mais rápido** |
| **Picking (Cena Esparsa, $M=1000$)** | Direto: `97 762.78` exatos/clk (`2.484 s`) | AABB: `0.07` exatos/clk (`0.954 s`) | **Rácio $1.46 \times 10^6$** ($2.60\times$ tempo) |
| **Picking (Cena Densa, $M=1000$)** | Direto: `18 617.37` exatos/clk (`0.470 s`) | AABB: `98.04` exatos/clk (`0.169 s`) | **Rácio $189.90\times$** ($2.78\times$ tempo) |

---

## Composição Artística

<p align="center">
  <img src="assets/art_group_131898_132163.png" alt="Composição Artística - Pikachu Noturno" width="480"/>
</p>

Cena vetorial original (`600x500` px) definida em [`scenes/art_group_131898_132163.vsc`](scenes/art_group_131898_132163.vsc) com **39 primitivas** (`17 CIRC`, `1 RECT`, `13 POLY` de 3 a 7 vértices, `8 SEG`), camadas `z_index` de `1` a `25` e *Alpha Blending* ($\alpha \in [0.20, 0.95]$).

---

## Integridade Académica e Transparência no Uso de IA

Em conformidade com as normas da unidade curricular (regime de utilização condicionada de IA — DETI/UA), declaramos de forma transparente o apoio tecnológico utilizado:

* **Claude Sonnet 5.5 (Anthropic):** planificação e divisão de tarefas; esclarecimento de conceitos (*tagged union*, `realloc`, Valgrind, Git); revisão de `primitive.c`, dos testes unitários e análise estática de `bench.c`; revisão final de gramática, coerência e formatação em LaTeX.
* **Google Gemini (`Flash 3.8`, `Pro Preview 3.1` e `4 Hydrogen`):**
  * `primitive.c`: desenvolvido integralmente por Henrique Gala; apoio conceptual, revisão e sugestões pontuais de robustez.
  * `vector_scene.c`: desenvolvido por Tomás Marques; revisão para deteção de erros lógicos, conformidade `const`, invariante `is_sorted`, gestão de memória e correção do *parser* `POLY` em `vector_scene_load_text`.
  * `unit_tests.c`: base dos docentes + testes das Fases 1–3 do grupo + casos complementares Fases 4–5 sugeridos com apoio de IA.
  * `bench.c`, `render_vsc.c`, *scripts* de gráficos e esqueleto inicial de `art_group_131898_132163.vsc`: gerados com apoio de IA e revistos, ajustados, compilados e executados pelos autores.
  * Relatório: revisão gramatical, clareza e estruturação em LaTeX.
* **Validação:** todo o código foi compilado com `-Wall -Wextra -Wpedantic -std=c17`, testado (`166/166` testes aprovados) e validado com Valgrind (`0 leaks`, `0 errors`) pelos autores, que assumem integral responsabilidade pelo projeto.

---

## Licença

O código desenvolvido pelos autores é disponibilizado sob a licença **[MIT](LICENSE)**. Os ficheiros de interface base (`.h`), `Makefile` base, `demo_app.c` e `example_scene.vsc` foram fornecidos pela equipa docente de AED da Universidade de Aveiro.
