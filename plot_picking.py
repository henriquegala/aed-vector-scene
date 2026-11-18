import pandas as pd
import matplotlib.pyplot as plt

# Ler dados reais do CSV
df = pd.read_csv("picking_results.csv")
esp = df[df["densidade"] == "esparsa"]
den = df[df["densidade"] == "densa"]

plt.rcParams.update({
    "font.size": 9,
    "axes.titlesize": 10,
    "axes.labelsize": 9,
    "legend.fontsize": 8,
})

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
print("Gráficos guardados em picking_analysis.pdf e picking_analysis.png")
