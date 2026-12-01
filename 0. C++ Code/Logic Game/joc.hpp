#ifndef JOC_H
#define JOC_H

#include <stdio.h>
#include <queue>
#include <string>
#include "info_joc.hpp"
#include "tauler.hpp"
#include "cuaMoviments.h"

using namespace std;

class Joc
{
public:
    ModeJoc menu(string& nomFitxerMoviments);
    void inicialitza(ModeJoc mode, const string& nomFitxerTauler, const string& nomFitxerMoviments);
    bool actualitza(int mousePosX, int mousePosY, bool mouseStatus);
    void finalitza();
    friend struct JocTest; // acces per als tests
private:
    Tauler m_tauler;
    bool m_fitxaSeleccionada = false;
    int m_filaSeleccionada = -1;
    int m_colSeleccionada = -1;
    ColorFitxa m_tornActual = COLOR_BLANC;

    ModeJoc m_mode = MODE_JOC_NORMAL;
    bool m_acabat = false;              // partida acabada (guanyador, bloqueig o taules)
    string m_missatgeFinal;
    bool m_clicAnterior = false;        // per detectar el moment de prémer el ratoli (flanc)
    int m_esperaOrdinador = 0;          // frames d'espera abans que l'ordinador jugui
    int m_jugadesSenseProgres = 0;      // jugades seguides sense captura ni moviment de fitxa normal
    string m_fitxerPartida;             // fitxer on es desen els moviments de la partida
    CuaMoviment m_cuaReplay;            // moviments pendents de reproduir (mode replay)

    void executaJugada(const Moviment& moviment);
    void comprovaFinalPartida();
    void jugaOrdinador();
    void gestionaClic(int fila, int col);
    bool carregaReplay(const string& nomFitxer);
    void desaMoviment(const Moviment& moviment);
};

#endif
