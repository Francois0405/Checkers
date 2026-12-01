// Tests de la logica del tauler (sense finestra grafica).
// S'executen amb: ctest --preset x86-debug
#include "tauler.hpp"

#include <iostream>
#include <string>

static int g_fallades = 0;

#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            std::cerr << "FALLA (linia " << __LINE__ << "): " #cond "\n";  \
            ++g_fallades;                                                   \
        }                                                                   \
    } while (0)

int main()
{
    // El test s'executa al directori de l'executable, on CMake copia data/
    Tauler t;
    t.inicialitza("data/Games/tauler_inicial.txt");
    t.actualitzaMovimentsValids();

    // Orientacio: fila 8 a dalt (negres), fila 1 a baix (blanques)
    const std::string inicial = t.toString();
    CHECK(inicial.rfind("8: _ X", 0) == 0);
    CHECK(inicial.find("1: O _ O") != std::string::npos);
    CHECK(t.getFitxa(Posicio("c3")).getTipus() == TIPUS_NORMAL);
    CHECK(t.getFitxa(Posicio("c3")).getColor() == COLOR_BLANC);
    CHECK(t.getFitxa(Posicio("b6")).getColor() == COLOR_NEGRE);

    // Moviments simples
    CHECK(!t.mouFitxa(Posicio("c3"), Posicio("c4")));  // no diagonal
    CHECK(t.mouFitxa(Posicio("c3"), Posicio("d4")));
    CHECK(t.getFitxa(Posicio("d4")).getColor() == COLOR_BLANC);
    CHECK(t.getFitxa(Posicio("c3")).getTipus() == TIPUS_EMPTY);
    CHECK(t.mouFitxa(Posicio("f6"), Posicio("e5")));   // negra

    // Captura obligatoria
    CHECK(t.hiHaCapturaGlobal(COLOR_BLANC));
    CHECK(t.esMovimentDeCaptura(Posicio("d4"), Posicio("f6")));
    CHECK(!t.mouFitxa(Posicio("a3"), Posicio("b4")));  // no es pot moure si hi ha captura
    CHECK(t.mouFitxa(Posicio("d4"), Posicio("f6")));   // menja e5
    CHECK(t.getFitxa(Posicio("e5")).getTipus() == TIPUS_EMPTY);
    CHECK(t.getFitxa(Posicio("f6")).getColor() == COLOR_BLANC);

    std::cerr << t.toString() << "\n";
    if (g_fallades == 0)
        std::cerr << "TOTS ELS TESTS OK\n";
    else
        std::cerr << g_fallades << " TEST(S) FALLATS\n";
    return g_fallades == 0 ? 0 : 1;
}
