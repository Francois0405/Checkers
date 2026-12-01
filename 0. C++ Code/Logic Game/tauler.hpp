#pragma once
/**
* FITXER tauler.hpp
* AUTOR Jennifer Martinez | Francois Liraud
* DATA 10/04/2025
* VERSIO 2.0
* Classe Tauler: tauler de dames, moviments valids i execucio de moviments.
*/

#include "posicio.hpp"
#include "fitxa.h"
#include <iostream>
#include <string>
#include <vector>

#ifndef TAULER_HPP
#define TAULER_HPP

const int N_FILES = 8;
const int N_COLUMNES = 8;
using namespace std;

/*
* CLASS Tauler
* Matriu 8x8 de Fitxa. Regles implementades (dames espanyoles / catalanes):
*  - Les fitxes normals mouen i capturen NOMES endavant, en diagonal.
*  - Les dames (D/R) mouen i capturen en qualsevol diagonal, a qualsevol distancia.
*  - La captura es obligatoria i s'ha de fer la cadena completa (no es pot parar a mig salt).
*  - Si hi ha varies captures possibles, s'ha d'escollir la que menja MES fitxes.
*  - Una mateixa fitxa rival no es pot capturar dues vegades en la mateixa jugada.
*/

class Tauler
{
public:
	Tauler();
	void inicialitza(const string& nomFitxer);

	// Recalcula els moviments valids de totes les fitxes (aplicant captura obligatoria i maxima)
	void actualitzaMovimentsValids();
	void getPosicionsPossibles(const Posicio& origen, vector<Posicio>& posicionsPossibles);

	// Mou la fitxa d'origen a desti si es un moviment valid. Retorna false si no ho es.
	bool mouFitxa(const Posicio& origen, const Posicio& desti);
	// Executa un moviment concret (sense validar-lo): elimina les fitxes saltades, mou i corona.
	// Retorna false si l'origen no te cap fitxa.
	bool executaMoviment(const Moviment& moviment);

	string toString() const;
	void visualitza() const;

	const Fitxa& getFitxa(const Posicio& pos) const;
	bool hiHaCapturaGlobal(ColorFitxa color);
	bool esMovimentDeCaptura(const Posicio& origen, const Posicio& desti) const;
	void bufaFitxa(const Posicio& pos);

	// Tots els moviments valids d'un color (cal haver cridat actualitzaMovimentsValids)
	vector<Moviment> getMovimentsColor(ColorFitxa color) const;
	int comptaFitxes(ColorFitxa color) const;

private:
	Fitxa m_tauler[N_FILES][N_COLUMNES];
	// Auxiliars
	bool esDinsTauler(int fila, int col) const;
	bool casellaLliure(int fila, int col, const Posicio& origen) const;
	void cercaCaptures(const Fitxa& fitxa, const Posicio& origen, const Posicio& pos,
		const Moviment& actual, bool capturades[N_FILES][N_COLUMNES], vector<Moviment>& resultats) const;
	void calculaMovimentsFitxa(int fila, int col);
	void filtraCapturaMaxima(ColorFitxa color);
};

#endif
