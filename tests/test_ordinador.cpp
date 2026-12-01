// Simula partides completes: blanques amb jugades aleatories, negres amb l'ordinador de Joc.
// Comprova que no hi ha excepcions, que el torn s'alterna i que cada partida acaba.
#include <cstdlib>
#include <iostream>
#include <chrono>

#include "joc.hpp"

// Te acces als interns de Joc (declarat friend a joc.hpp)
struct JocTest
{
    static int juga(int partida, long& maxMs)
    {
        Joc joc;
        joc.inicialitza(MODE_JOC_ORDINADOR, "data/Games/tauler_inicial.txt", "N/A");
        int plies = 0;
        int fallades = 0;
        while (!joc.m_acabat && plies < 600)
        {
            if (joc.m_tornActual == COLOR_BLANC)
            {
                std::vector<Moviment> movs = joc.m_tauler.getMovimentsColor(COLOR_BLANC);
                if (movs.empty()) { std::cerr << "FALLA: sense moviments pero no acabat\n"; ++fallades; break; }
                joc.executaJugada(movs[rand() % movs.size()]);
            }
            else
            {
                auto t0 = std::chrono::steady_clock::now();
                ColorFitxa abans = joc.m_tornActual;
                joc.jugaOrdinador();
                long ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - t0).count();
                if (ms > maxMs) maxMs = ms;
                if (!joc.m_acabat && joc.m_tornActual == abans)
                { std::cerr << "FALLA: l'ordinador no ha jugat\n"; ++fallades; break; }
            }
            ++plies;
        }
        std::cerr << "Partida " << partida << ": " << plies << " jugades, resultat: "
                  << (joc.m_acabat ? joc.m_missatgeFinal : "NO ACABADA") << "\n";
        if (!joc.m_acabat) ++fallades;
        return fallades;
    }
};

int main()
{
    int fallades = 0;
    srand(12345);
    long maxMs = 0;
    for (int p = 0; p < 6; ++p)
        fallades += JocTest::juga(p, maxMs);

    std::cerr << "Temps maxim per jugada de l'ordinador: " << maxMs << " ms\n";
    if (maxMs > 3000) { std::cerr << "FALLA: massa lent\n"; ++fallades; }
    std::cerr << (fallades == 0 ? "ORDINADOR OK\n" : "ORDINADOR FALLAT\n");
    return fallades == 0 ? 0 : 1;
}
