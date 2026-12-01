// Tests de regles: cadenes de captura, captura maxima, dames, coronacio i final de partida.
// S'executa al directori de l'executable (ctest).
#include "tauler.hpp"

#include <fstream>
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

static Tauler carrega(const std::string& contingut)
{
    {
        std::ofstream f("tauler_test.txt");
        f << contingut;
    }
    Tauler t;
    t.inicialitza("tauler_test.txt");
    t.actualitzaMovimentsValids();
    return t;
}

static int numMoviments(const Tauler& t, const char* pos)
{
    return t.getFitxa(Posicio(pos)).getNumMovimentsValids();
}

int main()
{
    // 1. Cadena completa: c3 x d4 -> e5 x f6 -> g7. No es pot parar a e5.
    {
        Tauler t = carrega("O c3\nX d4\nX f6\n");
        CHECK(numMoviments(t, "c3") == 1);
        CHECK(!t.mouFitxa(Posicio("c3"), Posicio("e5")));
        CHECK(t.mouFitxa(Posicio("c3"), Posicio("g7")));
        CHECK(t.getFitxa(Posicio("d4")).getTipus() == TIPUS_EMPTY);
        CHECK(t.getFitxa(Posicio("f6")).getTipus() == TIPUS_EMPTY);
        CHECK(t.getFitxa(Posicio("g7")).getColor() == COLOR_BLANC);
    }

    // 2. Captura maxima: e3 menja 2 (g5, e7); a3 nomes en menjaria 1 -> a3 no es pot moure
    {
        Tauler t = carrega("O a3\nX b4\nO e3\nX f4\nX f6\n");
        CHECK(numMoviments(t, "a3") == 0);
        CHECK(!t.mouFitxa(Posicio("a3"), Posicio("c5")));
        CHECK(t.mouFitxa(Posicio("e3"), Posicio("e7")));
        CHECK(t.comptaFitxes(COLOR_NEGRE) == 1);
    }

    // 3. Captura obligatoria: no es pot fer un moviment simple amb una altra fitxa
    {
        Tauler t = carrega("O a3\nO h2\nX b4\n");
        CHECK(!t.mouFitxa(Posicio("h2"), Posicio("g3")));
        CHECK(t.mouFitxa(Posicio("a3"), Posicio("c5")));
    }

    // 4. Fitxes normals NO capturen endarrere
    {
        Tauler t = carrega("O d4\nX c3\nX e3\n");
        CHECK(!t.hiHaCapturaGlobal(COLOR_BLANC));
        CHECK(numMoviments(t, "d4") == 2); // c5 i e5
    }

    // 5. Dama voladora: mou a qualsevol distancia i captura aterrant a qualsevol casella buida
    {
        Tauler t = carrega("D a1\nX c3\n");
        CHECK(numMoviments(t, "a1") == 5);       // d4,e5,f6,g7,h8
        CHECK(t.mouFitxa(Posicio("a1"), Posicio("f6")));
        CHECK(t.getFitxa(Posicio("c3")).getTipus() == TIPUS_EMPTY);
    }
    {
        Tauler t = carrega("D a1\n");
        CHECK(numMoviments(t, "a1") == 7);
    }

    // 6. Dama: no pot saltar dues fitxes seguides ni una propia
    {
        Tauler t = carrega("D a1\nX c3\nX d4\n");
        CHECK(numMoviments(t, "a1") == 1); // nomes b2
        CHECK(!t.hiHaCapturaGlobal(COLOR_BLANC));
    }
    {
        Tauler t = carrega("D a1\nO c3\nX e5\n");
        CHECK(!t.hiHaCapturaGlobal(COLOR_BLANC));
    }

    // 7. Dama amb cadena i sense bucles infinits (la fitxa capturada no es pot tornar a saltar)
    {
        Tauler t = carrega("D a1\nX c3\nX e3\nX e5\n");
        CHECK(t.hiHaCapturaGlobal(COLOR_BLANC));
        CHECK(t.getFitxa(Posicio("a1")).getMovimentValid(0).getNumCaptures() >= 2);
        Moviment m = t.getFitxa(Posicio("a1")).getMovimentValid(0);
        CHECK(t.mouFitxa(m.getPosicioInicial(), m.getPosicioFinal()));
        CHECK(t.comptaFitxes(COLOR_NEGRE) == 3 - m.getNumCaptures());
    }

    // 8. Coronacio
    {
        Tauler t = carrega("O b7\nX h2\n");
        CHECK(t.mouFitxa(Posicio("b7"), Posicio("a8")));
        CHECK(t.getFitxa(Posicio("a8")).getTipus() == TIPUS_DAMA);
        Tauler n = carrega("X b2\nO h8\n");
        CHECK(n.mouFitxa(Posicio("b2"), Posicio("a1")));
        CHECK(n.getFitxa(Posicio("a1")).getTipus() == TIPUS_DAMA);
    }

    // 9. Captura que acaba a la fila de coronacio corona la fitxa
    {
        Tauler t = carrega("O c6\nX d7\nX a1\n");
        CHECK(t.mouFitxa(Posicio("c6"), Posicio("e8")));
        CHECK(t.getFitxa(Posicio("e8")).getTipus() == TIPUS_DAMA);
    }

    // 10. Final: sense moviments
    {
        Tauler u = carrega("O a1\n");
        CHECK(u.getMovimentsColor(COLOR_NEGRE).empty());
        CHECK(!u.getMovimentsColor(COLOR_BLANC).empty());
    }

    std::cerr << (g_fallades == 0 ? "TOTS ELS TESTS DE REGLES OK\n" : "TESTS DE REGLES FALLATS\n");
    return g_fallades == 0 ? 0 : 1;
}
