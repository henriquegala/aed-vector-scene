import os
import pandas as pd
import matplotlib.pyplot as plt

# Estilo global uniforme para todas as figuras do relatório
plt.rcParams.update({
    "font.size": 9,
    "axes.titlesize": 10,
    "axes.labelsize": 9,
    "legend.fontsize": 7.5,
})


def gerar_graficos_picking(csv_path="picking_results.csv"):
    if not os.path.exists(csv_path):
        print(f"[AVISO] Ficheiro '{csv_path}' não encontrado. Gráficos de picking ignorados.")
        return

    df = pd.read_csv(csv_path)
    esp = df[df["densidade"] == "esparsa"]
    den = df[df["densidade"] == "densa"]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.5, 3.8), dpi=300)

    # --- Painel 1: Testes exatos por clique (escala log-log) ---
    ax1.loglog(esp["N"], esp["exact_dir_clique"], "o-", label="Direta - Esparsa")
    ax1.loglog(esp["N"], esp["exact_opt_clique"], "o--", label="AABB - Esparsa")
    ax1.loglog(den["N"], den["exact_dir_clique"], "s-", label="Direta - Densa")
    ax1.loglog(den["N"], den["exact_opt_clique"], "s--", label="AABB - Densa")

    ax1.set_title("Testes Geométricos Exatos por Clique")
    ax1.set_xlabel("Número de Primitivas (N)")
    ax1.set_ylabel("Testes exatos / clique (escala log)")
    ax1.grid(True, which="both", linestyle=":", alpha=0.6)
    ax1.legend(loc="best", frameon=True)

    # --- Painel 2: Tempo de execução para M = 1000 cliques (escala log-log) ---
    ax2.loglog(esp["N"], esp["tempo_dir_s"], "o-", label="Direta - Esparsa")
    ax2.loglog(esp["N"], esp["tempo_opt_s"], "o--", label="AABB - Esparsa")
    ax2.loglog(den["N"], den["tempo_dir_s"], "s-", label="Direta - Densa")
    ax2.loglog(den["N"], den["tempo_opt_s"], "s--", label="AABB - Densa")

    ax2.set_title("Tempo de Execução (M = 1000 cliques, mediana)")
    ax2.set_xlabel("Número de Primitivas (N)")
    ax2.set_ylabel("Tempo (s) (escala log)")
    ax2.grid(True, which="both", linestyle=":", alpha=0.6)
    ax2.legend(loc="best", frameon=True)

    plt.tight_layout()
    plt.savefig("picking_analysis.pdf", bbox_inches="tight")
    plt.savefig("picking_analysis.png", dpi=300, bbox_inches="tight")
    plt.close(fig)
    print("Gráficos de picking guardados em 'picking_analysis.pdf' e 'picking_analysis.png'.")


def gerar_graficos_ordenacao(csv_path="sorting_results.csv"):
    if not os.path.exists(csv_path):
        print(f"[AVISO] Ficheiro '{csv_path}' não encontrado. Gráficos de ordenação ignorados.")
        return

    df = pd.read_csv(csv_path)
    ord_df = df[df["distribuicao"] == "ordenada"]
    inv_df = df[df["distribuicao"] == "inversa"]
    ale_df = df[df["distribuicao"] == "aleatoria"]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.5, 3.8), dpi=300)

    configs = [
        (ord_df, "Ordenada", "tab:green"),
        (ale_df, "Aleatória", "tab:blue"),
        (inv_df, "Inversa", "tab:red"),
    ]

    # --- Painel 1: Número de Comparações (escala log-log) ---
    for sub, label, color in configs:
        ax1.loglog(sub["N"], sub["ins_comparisons"], "o-", color=color,
                   label=f"Insertion - {label}")
        ax1.loglog(sub["N"], sub["mrg_comparisons"], "s--", color=color, alpha=0.8,
                   label=f"Merge - {label}")

    ax1.set_title("Número de Comparações por Algoritmo")
    ax1.set_xlabel("Número de Primitivas (N)")
    ax1.set_ylabel("Comparações (escala log)")
    ax1.grid(True, which="both", linestyle=":", alpha=0.6)
    ax1.legend(loc="upper left", ncol=2, frameon=True)

    # --- Painel 2: Tempo de Execução mediano (escala log-log) ---
    for sub, label, color in configs:
        ax2.loglog(sub["N"], sub["tempo_ins_s"], "o-", color=color,
                   label=f"Insertion - {label}")
        ax2.loglog(sub["N"], sub["tempo_mrg_s"], "s--", color=color, alpha=0.8,
                   label=f"Merge - {label}")

    ax2.set_title("Tempo de Execução (mediana de 5 execuções)")
    ax2.set_xlabel("Número de Primitivas (N)")
    ax2.set_ylabel("Tempo (s) (escala log)")
    ax2.grid(True, which="both", linestyle=":", alpha=0.6)
    ax2.legend(loc="upper left", ncol=2, frameon=True)

    plt.tight_layout()
    plt.savefig("sorting_analysis.pdf", bbox_inches="tight")
    plt.savefig("sorting_analysis.png", dpi=300, bbox_inches="tight")
    plt.close(fig)
    print("Gráficos de ordenação guardados em 'sorting_analysis.pdf' e 'sorting_analysis.png'.")


if __name__ == "__main__":
    gerar_graficos_picking()
    gerar_graficos_ordenacao()
