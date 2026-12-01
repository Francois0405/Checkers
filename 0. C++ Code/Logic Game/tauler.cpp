#include "tauler.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include "GraphicManager.h"
#include "info_joc.hpp"

using namespace std;
/**
* FITXER tauler.cpp
* AUTOR Jennifer Martinez | Francois Liraud
* DATA 10/04/2025
* VERSIO 2.0
*/

static const int DIRECCIONS[4][2] = { {1, 1}, {1, -1}, {-1, 1}, {-1, -1} };

// Constructor: tauler buit.
Tauler::Tauler()
{
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
            m_tauler[i][j] = Fitxa(TIPUS_EMPTY, COLOR_BLANC, Posicio(i, j));
}

// Carrega el tauler des d'un fitxer ("O a1", "X b8", "D c3", "R d4", ...).
void Tauler::inicialitza(const string& nomFitxer)
{
    ifstream fitxer(nomFitxer);
    if (!fitxer.is_open())
    {
        cout << "[ERROR] inicialitza()      Fitxer no trobat: " << nomFitxer << endl;
        throw runtime_error("ERROR: Fitxer no trobat: " + nomFitxer);
    }

    // Buidem el tauler abans de carregar (per si es crida dues vegades)
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
            m_tauler[i][j] = Fitxa(TIPUS_EMPTY, COLOR_BLANC, Posicio(i, j));

    char tipus;
    string posicioStr;
    while (fitxer >> tipus >> posicioStr)
    {
        Posicio posicio(posicioStr);
        TipusFitxa tipusFitxa;
        ColorFitxa color = COLOR_BLANC;

        switch (tipus) {
        case 'O': tipusFitxa = TIPUS_NORMAL; color = COLOR_BLANC; break;
        case 'X': tipusFitxa = TIPUS_NORMAL; color = COLOR_NEGRE; break;
        case 'D': tipusFitxa = TIPUS_DAMA;   color = COLOR_BLANC; break;
        case 'R': tipusFitxa = TIPUS_DAMA;   color = COLOR_NEGRE; break;
        default:  tipusFitxa = TIPUS_EMPTY;  break;
        }
        m_tauler[posicio.getFila()][posicio.getColumna()] = Fitxa(tipusFitxa, color, posicio);
    }
}

bool Tauler::esDinsTauler(int fila, int col) const
{
    return (fila >= 0 && fila < N_FILES && col >= 0 && col < N_COLUMNES);
}

// Una casella es "lliure" si esta buida o es la casella d'origen de la fitxa que es mou
// (la fitxa ja no hi es mentre fa la cadena de salts).
bool Tauler::casellaLliure(int fila, int col, const Posicio& origen) const
{
    return m_tauler[fila][col].getTipus() == TIPUS_EMPTY ||
        (fila == origen.getFila() && col == origen.getColumna());
}

// Posicions on pot anar una fitxa (segons els seus moviments valids).
void Tauler::getPosicionsPossibles(const Posicio& origen, vector<Posicio>& posicionsPossibles)
{
    posicionsPossibles.clear();
    if (!esDinsTauler(origen.getFila(), origen.getColumna()))
        return;
    const Fitxa& fitxa = m_tauler[origen.getFila()][origen.getColumna()];
    for (int i = 0; i < fitxa.getNumMovimentsValids(); ++i)
        posicionsPossibles.push_back(fitxa.getMovimentValid(i).getPosicioFinal());
}

/*
* cercaCaptures
* Busca recursivament les cadenes COMPLETES de captures d'una fitxa.
*  - Les fitxes ja capturades en aquesta jugada romanen al tauler com a obstacle
*    i no es poden tornar a saltar (evita bucles infinits amb les dames).
*  - Una dama pot aterrar a qualsevol casella buida darrere de l'enemic.
*  - Nomes es desa el moviment quan no es pot continuar saltant.
*/
void Tauler::cercaCaptures(const Fitxa& fitxa, const Posicio& origen, const Posicio& pos,
    const Moviment& actual, bool capturades[N_FILES][N_COLUMNES], vector<Moviment>& resultats) const
{
    bool esDama = (fitxa.getTipus() == TIPUS_DAMA);
    int dirEndavant = (fitxa.getColor() == COLOR_BLANC) ? -1 : 1;

    for (int d = 0; d < 4; ++d)
    {
        int df = DIRECCIONS[d][0];
        int dc = DIRECCIONS[d][1];
        if (!esDama && df != dirEndavant)
            continue; // les fitxes normals nomes capturen endavant

        int f = pos.getFila() + df;
        int c = pos.getColumna() + dc;
        if (esDama)
            while (esDinsTauler(f, c) && casellaLliure(f, c, origen)) { f += df; c += dc; }

        if (!esDinsTauler(f, c))
            continue;
        const Fitxa& enemic = m_tauler[f][c];
        if (enemic.getTipus() == TIPUS_EMPTY || enemic.getColor() == fitxa.getColor() || capturades[f][c])
            continue;

        int lf = f + df;
        int lc = c + dc;
        while (esDinsTauler(lf, lc) && casellaLliure(lf, lc, origen))
        {
            Posicio aterratge(lf, lc);
            Moviment nou = actual;
            nou.afegeixPosicio(aterratge);

            capturades[f][c] = true;
            size_t abans = resultats.size();
            cercaCaptures(fitxa, origen, aterratge, nou, capturades, resultats);
            capturades[f][c] = false;

            if (resultats.size() == abans) // no es pot continuar: cadena completa
            {
                nou.setEsMovimentDeCaptura(true);
                resultats.push_back(nou);
            }
            if (!esDama)
                break;
            lf += df;
            lc += dc;
        }
    }
}

// Calcula els moviments d'una fitxa: captures si n'hi ha, sino moviments simples.
void Tauler::calculaMovimentsFitxa(int fila, int col)
{
    if (!esDinsTauler(fila, col))
        return;

    Fitxa& fitxa = m_tauler[fila][col];
    Posicio origen(fila, col);
    fitxa.resetMovimentsValids();
    if (fitxa.getTipus() == TIPUS_EMPTY)
        return;

    bool capturades[N_FILES][N_COLUMNES] = {};
    vector<Moviment> captures;
    cercaCaptures(fitxa, origen, origen, Moviment(origen), capturades, captures);

    for (const Moviment& m : captures)
        fitxa.afegeixMovimentValid(m);

    if (!captures.empty())
        return;

    if (fitxa.getTipus() == TIPUS_NORMAL)
    {
        int dir = (fitxa.getColor() == COLOR_BLANC) ? -1 : 1;
        for (int dc = -1; dc <= 1; dc += 2)
        {
            int nf = fila + dir;
            int nc = col + dc;
            if (esDinsTauler(nf, nc) && m_tauler[nf][nc].getTipus() == TIPUS_EMPTY)
            {
                Moviment m(origen);
                m.afegeixPosicio(Posicio(nf, nc));
                fitxa.afegeixMovimentValid(m);
            }
        }
    }
    else
    {
        for (int d = 0; d < 4; ++d)
        {
            int f = fila + DIRECCIONS[d][0];
            int c = col + DIRECCIONS[d][1];
            while (esDinsTauler(f, c) && m_tauler[f][c].getTipus() == TIPUS_EMPTY)
            {
                Moviment m(origen);
                m.afegeixPosicio(Posicio(f, c));
                fitxa.afegeixMovimentValid(m);
                f += DIRECCIONS[d][0];
                c += DIRECCIONS[d][1];
            }
        }
    }
}

// Si un color te captures, nomes es valen les que mengen mes fitxes; la resta de moviments s'eliminen.
void Tauler::filtraCapturaMaxima(ColorFitxa color)
{
    int maxim = 0;
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
        {
            const Fitxa& f = m_tauler[i][j];
            if (f.getTipus() == TIPUS_EMPTY || f.getColor() != color) continue;
            for (int k = 0; k < f.getNumMovimentsValids(); ++k)
                if (f.getMovimentValid(k).getNumCaptures() > maxim)
                    maxim = f.getMovimentValid(k).getNumCaptures();
        }

    if (maxim == 0)
        return;

    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
        {
            Fitxa& f = m_tauler[i][j];
            if (f.getTipus() == TIPUS_EMPTY || f.getColor() != color) continue;
            vector<Moviment> bons;
            for (int k = 0; k < f.getNumMovimentsValids(); ++k)
                if (f.getMovimentValid(k).getNumCaptures() == maxim)
                    bons.push_back(f.getMovimentValid(k));
            f.resetMovimentsValids();
            for (const Moviment& m : bons)
                f.afegeixMovimentValid(m);
        }
}

void Tauler::actualitzaMovimentsValids()
{
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
        {
            m_tauler[i][j].setPosicio(Posicio(i, j));
            calculaMovimentsFitxa(i, j);
        }
    filtraCapturaMaxima(COLOR_BLANC);
    filtraCapturaMaxima(COLOR_NEGRE);
}

bool Tauler::executaMoviment(const Moviment& mov)
{
    if (mov.getNumPosicions() < 2)
        return false;
    Posicio origen = mov.getPosicioInicial();
    Posicio desti = mov.getPosicioFinal();
    if (m_tauler[origen.getFila()][origen.getColumna()].getTipus() == TIPUS_EMPTY)
        return false;

    // Elimina les fitxes saltades: qualsevol fitxa entre dos punts consecutius del moviment
    for (int i = 1; i < mov.getNumPosicions(); ++i)
    {
        int f1 = mov.getPosicio(i - 1).getFila(), c1 = mov.getPosicio(i - 1).getColumna();
        int f2 = mov.getPosicio(i).getFila(),     c2 = mov.getPosicio(i).getColumna();
        int df = (f2 > f1) ? 1 : -1;
        int dc = (c2 > c1) ? 1 : -1;
        for (int f = f1 + df, c = c1 + dc; f != f2 && c != c2; f += df, c += dc)
            if (m_tauler[f][c].getTipus() != TIPUS_EMPTY)
                m_tauler[f][c] = Fitxa(TIPUS_EMPTY, COLOR_BLANC, Posicio(f, c));
    }

    Fitxa fitxa = m_tauler[origen.getFila()][origen.getColumna()];
    m_tauler[origen.getFila()][origen.getColumna()] = Fitxa(TIPUS_EMPTY, COLOR_BLANC, origen);
    fitxa.setPosicio(desti);
    m_tauler[desti.getFila()][desti.getColumna()] = fitxa;

    // Corona si arriba al final
    Fitxa& ara = m_tauler[desti.getFila()][desti.getColumna()];
    if (ara.getTipus() == TIPUS_NORMAL &&
        ((ara.getColor() == COLOR_BLANC && desti.getFila() == 0) ||
         (ara.getColor() == COLOR_NEGRE && desti.getFila() == N_FILES - 1)))
        ara.convertirADama();

    actualitzaMovimentsValids();
    return true;
}

bool Tauler::mouFitxa(const Posicio& origen, const Posicio& desti)
{
    actualitzaMovimentsValids();
    const Fitxa& fitxa = m_tauler[origen.getFila()][origen.getColumna()];
    if (fitxa.getTipus() == TIPUS_EMPTY)
        return false;

    for (int i = 0; i < fitxa.getNumMovimentsValids(); ++i)
    {
        if (fitxa.getMovimentValid(i).getPosicioFinal() == desti)
        {
            Moviment mov = fitxa.getMovimentValid(i); // copia: executaMoviment modifica el tauler
            return executaMoviment(mov);
        }
    }
    return false;
}

string Tauler::toString() const
{
    string s;
    int fila = 8;
    for (int i = 0; i < N_FILES; i++)
    {
        s += to_string(fila) + ": ";
        for (int j = 0; j < N_COLUMNES; j++)
        {
            s += m_tauler[i][j].getLletra();
            s += " ";
        }
        s += "\n";
        fila--;
    }
    s += "   a b c d e f g h";
    return s;
}

void Tauler::visualitza() const
{
    GraphicManager::getInstance()->drawSprite(GRAFIC_TAULER, POS_X_TAULER, POS_Y_TAULER);
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
            m_tauler[i][j].visualitza();
}

const Fitxa& Tauler::getFitxa(const Posicio& pos) const
{
    return m_tauler[pos.getFila()][pos.getColumna()];
}

bool Tauler::hiHaCapturaGlobal(ColorFitxa color)
{
    for (int i = 0; i < N_FILES; i++)
        for (int j = 0; j < N_COLUMNES; j++)
        {
            const Fitxa& f = m_tauler[i][j];
            if (f.getTipus() != TIPUS_EMPTY && f.getColor() == color)
                for (int k = 0; k < f.getNumMovimentsValids(); ++k)
                    if (f.getMovimentValid(k).getEsMovimentDeCaptura())
                        return true;
        }
    return false;
}

bool Tauler::esMovimentDeCaptura(const Posicio& origen, const Posicio& desti) const
{
    if (!esDinsTauler(origen.getFila(), origen.getColumna()))
        return false;
    const Fitxa& fitxa = m_tauler[origen.getFila()][origen.getColumna()];
    for (int i = 0; i < fitxa.getNumMovimentsValids(); ++i)
    {
        const Moviment& m = fitxa.getMovimentValid(i);
        if (m.getPosicioFinal() == desti && m.getEsMovimentDeCaptura())
            return true;
    }
    return false;
}

void Tauler::bufaFitxa(const Posicio& pos)
{
    if (esDinsTauler(pos.getFila(), pos.getColumna()))
        m_tauler[pos.getFila()][pos.getColumna()] = Fitxa(TIPUS_EMPTY, COLOR_BLANC, pos);
}

vector<Moviment> Tauler::getMovimentsColor(ColorFitxa color) const
{
    vector<Moviment> moviments;
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
        {
            const Fitxa& f = m_tauler[i][j];
            if (f.getTipus() != TIPUS_EMPTY && f.getColor() == color)
                for (int k = 0; k < f.getNumMovimentsValids(); ++k)
                    moviments.push_back(f.getMovimentValid(k));
        }
    return moviments;
}

int Tauler::comptaFitxes(ColorFitxa color) const
{
    int n = 0;
    for (int i = 0; i < N_FILES; ++i)
        for (int j = 0; j < N_COLUMNES; ++j)
            if (m_tauler[i][j].getTipus() != TIPUS_EMPTY && m_tauler[i][j].getColor() == color)
                ++n;
    return n;
}
