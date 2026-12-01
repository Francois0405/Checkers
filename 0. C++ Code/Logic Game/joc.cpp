//
//  CurrentGame.cpp
//  LearnChess
//
//  Created by Enric Vergara on 21/2/22.
//

#include "joc.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include "GraphicManager.h"

// Fitxer on es desa l'ultima partida (al directori de l'executable)
static const char* FITXER_PARTIDA_PER_DEFECTE = "partida_guardada.txt";
// Profunditat de cerca de l'ordinador i espera (frames) perque es vegi la seva jugada
static const int PROFUNDITAT_ORDINADOR = 4;
static const int FRAMES_ESPERA_ORDINADOR = 30;
// Taules: jugades (de tots dos jugadors) seguides sense captures ni moviment de fitxes normals
static const int MAX_JUGADES_SENSE_PROGRES = 80;

// --- Auxiliars portables (abans es feia servir system("CLS") / system("pause"), nomes Windows) ---
static void netejaConsola()
{
#ifdef _WIN32
    system("CLS");
#else
    cout << "\033[2J\033[H" << flush;
#endif
}

static void esperaIntro()
{
    cout << "Premeu Intro per continuar..." << flush;
    cin.clear();
    cin.ignore(10000, '\n'); // descarta el salt de linia pendent
    cin.get();
}

ModeJoc Joc::menu(string& nomFitxerMoviments)
{
	cout << "    ___             ______      ______                          " << endl
		<< "   |_  |            |  _  \\     |  _  \\                         " << endl
		<< "     | | ___   ___  | | | |___  | | | |__ _ _ __ ___   ___  ___ " << endl
		<< "     | |/ _ \\ / __| | | | / _ \\ | | | / _` | '_ ` _ \\ / _ \\/ __|" << endl
		<< "/ \\__/ / (_) | (__  | |/ /  __/ | |/ / (_| | | | | | |  __/\\__ \\ " << endl
		<< " \\____/ \\___/ \\___| |___/ \\___| |___/ \\__,_|_| |_| |_|\\___||___/" << endl << endl;

	cout << endl << "==============================================================" << endl << endl;
	cout << "1. Jugar contra un adversari" << endl
		<< "2. Visualitzar una partida (Replay)" << endl
		<< "3. Jugar contra un ordinador (tu portes les blanques)" << endl;

	int opcio = 0;
	bool valida = false;
	while (!valida)
	{
		cout << endl << "Trieu una opcio: ";
		if (cin >> opcio && opcio >= 1 && opcio <= 3)
			valida = true;
		else
		{
			if (cin.eof())
				throw runtime_error("[ERROR] ENTRADA TANCADA");
			cin.clear();
			cin.ignore(10000, '\n');
			cout << "ERROR: Trieu una opcio valida (1-3)." << endl;
		}
	}

	ModeJoc mode = MODE_JOC_NORMAL;
	if (opcio == 2) mode = MODE_JOC_REPLAY;
	else if (opcio == 3) mode = MODE_JOC_ORDINADOR;

	netejaConsola();
	if (mode == MODE_JOC_NORMAL || mode == MODE_JOC_ORDINADOR)
	{
		cout << "=== COM JUGAR A LES DAMES ===" << endl << endl;
		cout << "1. TORNS:" << endl;
		cout << "   - Blanques (O) comencen, despres negres (X)." << endl;
		if (mode == MODE_JOC_ORDINADOR)
			cout << "   - Tu jugues amb les blanques; l'ordinador juga amb les negres." << endl;
		cout << endl;

		cout << "2. MOVIMENTS:" << endl;
		cout << "   - Fitxes normals: Diagonal endavant (tambe capturen nomes endavant)." << endl;
		cout << "   - Dames (D/R): Qualsevol diagonal pot saltar varies caselles." << endl;
		cout << "   - Caselles verdes: Moviments possibles." << endl << endl;

		cout << "3. CAPTURES OBLIGATORIES:" << endl;
		cout << "   - Has de menjar si pots; nomes es poden triar les captures valides." << endl;
		cout << "   - Cal fer el salt complet, i la captura que mengi MES fitxes." << endl << endl;

		cout << "4. DAMES:" << endl;
		cout << "   - Arriba al final del tauler per convertir-te en dama." << endl << endl;

		cout << "5. VICTORIA:" << endl;
		cout << "   - Menja totes les fitxes rivals o bloqueja-les." << endl;
		cout << "   - Taules si passen " << MAX_JUGADES_SENSE_PROGRES << " jugades sense captures ni moviments de fitxes normals." << endl << endl;

		cout << "CONTROLS:" << endl;
		cout << "   - [CLIC]: Selecciona i mou." << endl;
		cout << "   - [ESC]: Surt del joc." << endl;
		cout << "   - La partida es desa a '" << FITXER_PARTIDA_PER_DEFECTE << "' (per al mode replay)." << endl << endl;

		cout << "Que comenci el joc!" << endl;
		esperaIntro();
		netejaConsola();
	}
	else if (mode == MODE_JOC_REPLAY)
	{
		cout << "=== MODO REPLAY DE DAMES ===" << endl << endl;
		cout << "Aquest mode reprodueix una partida guardada anteriorment." << endl;
		cout << "Cada clic avancara un moviment de la partida." << endl << endl;

		cout << "COM FUNCIONA:" << endl;
		cout << "1. CARREGA LA PARTIDA:" << endl;
		cout << "   - Introdueix el nom o ruta de l'arxiu guardat (p. ex. " << FITXER_PARTIDA_PER_DEFECTE << ")." << endl;
		cout << "   - El sistema llegira els moviments i els mostrara pas a pas." << endl << endl;

		cout << "2. REPRODUCCIO:" << endl;
		cout << "   - Fes clic per veure cada moviment consecutiu." << endl;
		cout << "   - Les fitxes es mouran automaticament segons la partida original." << endl;

		cout << "3. CONTROLS:" << endl;
		cout << "   - [CLIC]: Avancar al seguent moviment." << endl;
		cout << "   - [ESC]: Sortir del mode replay." << endl << endl;

		cout << "Introdueix el nom o ruta de l'arxiu que vols reproduir:" << endl;
		cout << "> ";
		cin >> nomFitxerMoviments;
		esperaIntro();
		netejaConsola();
	}

	return mode;
}

void Joc::inicialitza(ModeJoc mode, const string& nomFitxerTauler, const string& nomFitxerMoviments)
{
	srand((unsigned)time(nullptr));
	m_mode = mode;
	m_acabat = false;
	m_missatgeFinal.clear();
	m_tornActual = COLOR_BLANC;
	m_fitxaSeleccionada = false;
	m_jugadesSenseProgres = 0;
	m_esperaOrdinador = 0;

	m_tauler.inicialitza(nomFitxerTauler);
	m_tauler.actualitzaMovimentsValids();

	if (mode == MODE_JOC_NORMAL || mode == MODE_JOC_ORDINADOR)
	{
		// Comencem una partida nova: buidem el fitxer de moviments
		m_fitxerPartida = FITXER_PARTIDA_PER_DEFECTE;
		ofstream(m_fitxerPartida, ios::trunc);
		comprovaFinalPartida();
	}
	else if (mode == MODE_JOC_REPLAY)
	{
		if (!carregaReplay(nomFitxerMoviments))
		{
			m_acabat = true;
			m_missatgeFinal = "No s'ha pogut llegir la partida";
		}
	}
}

// Llegeix un fitxer amb un moviment per linia ("c3 d4", "d4 f6 d8", ...) i els afegeix a la cua.
bool Joc::carregaReplay(const string& nomFitxer)
{
	ifstream fitxer(nomFitxer);
	if (!fitxer.is_open())
	{
		cout << "[ERROR] No s'ha pogut obrir el fitxer de moviments: " << nomFitxer << endl;
		return false;
	}

	string linia;
	int numLinia = 0;
	while (getline(fitxer, linia))
	{
		++numLinia;
		istringstream ss(linia);
		string token;
		Moviment mov;
		int n = 0;
		try
		{
			while (ss >> token)
			{
				if (n == 0)
					mov = Moviment(Posicio(token));
				else
					mov.afegeixPosicio(Posicio(token));
				++n;
			}
		}
		catch (const exception& e)
		{
			cout << "[ERROR] Linia " << numLinia << " no valida (" << e.what() << "), s'atura la lectura." << endl;
			return !m_cuaReplay.empty();
		}
		if (n >= 2)
			m_cuaReplay.push(mov);
	}
	return true;
}

void Joc::desaMoviment(const Moviment& moviment)
{
	if (m_fitxerPartida.empty())
		return;
	ofstream fitxer(m_fitxerPartida, ios::app);
	for (int i = 0; i < moviment.getNumPosicions(); ++i)
		fitxer << (i ? " " : "") << moviment.getPosicio(i).toString();
	fitxer << "\n";
}

// Comprova si el jugador que te el torn pot moure; si no, la partida s'ha acabat.
void Joc::comprovaFinalPartida()
{
	if (m_tauler.getMovimentsColor(m_tornActual).empty())
	{
		m_acabat = true;
		bool guanyenBlanques = (m_tornActual == COLOR_NEGRE);
		if (m_mode == MODE_JOC_ORDINADOR)
			m_missatgeFinal = guanyenBlanques ? "Has guanyat!" : "Guanya l'ordinador";
		else
			m_missatgeFinal = guanyenBlanques ? "Guanyen les BLANQUES" : "Guanyen les NEGRES";
	}
	else if (m_jugadesSenseProgres >= MAX_JUGADES_SENSE_PROGRES)
	{
		m_acabat = true;
		m_missatgeFinal = "TAULES";
	}
}

// Executa una jugada ja validada, la desa, canvia el torn i comprova el final.
void Joc::executaJugada(const Moviment& moviment)
{
	Posicio origen = moviment.getPosicioInicial();
	bool eraNormal = (m_tauler.getFitxa(origen).getTipus() == TIPUS_NORMAL);

	if (!m_tauler.executaMoviment(moviment))
		return;
	desaMoviment(moviment);

	if (moviment.getEsMovimentDeCaptura() || eraNormal)
		m_jugadesSenseProgres = 0;
	else
		++m_jugadesSenseProgres;

	m_fitxaSeleccionada = false;
	m_tornActual = (m_tornActual == COLOR_BLANC) ? COLOR_NEGRE : COLOR_BLANC;
	m_esperaOrdinador = 0;
	comprovaFinalPartida();
}

// --- Intel.ligencia artificial: negamax amb poda alfa-beta ---------------------------------------

static const int INFINIT = 1000000;

// Valor del tauler des del punt de vista de 'color': material, dames i avanc de les fitxes normals.
static int avalua(const Tauler& t, ColorFitxa color)
{
	int puntuacio = 0;
	for (int i = 0; i < N_FILES; ++i)
		for (int j = 0; j < N_COLUMNES; ++j)
		{
			const Fitxa& f = t.getFitxa(Posicio(i, j));
			if (f.getTipus() == TIPUS_EMPTY)
				continue;
			int valor;
			if (f.getTipus() == TIPUS_DAMA)
				valor = 350;
			else
			{
				int avanc = (f.getColor() == COLOR_BLANC) ? (N_FILES - 1 - i) : i; // 0..7
				valor = 100 + avanc * 4;
				if (j >= 2 && j <= 5) valor += 2; // lleuger bonus al centre
			}
			puntuacio += (f.getColor() == color) ? valor : -valor;
		}
	return puntuacio;
}

static int negamax(const Tauler& t, ColorFitxa color, int profunditat, int alfa, int beta)
{
	vector<Moviment> moviments = t.getMovimentsColor(color);
	if (moviments.empty())
		return -INFINIT / 2 + (PROFUNDITAT_ORDINADOR - profunditat); // sense moviments: perd (millor perdre tard)

	// Al limit de profunditat nomes seguim si hi ha captures pendents (evita errors d'horitzo)
	if (profunditat <= 0 && (!moviments[0].getEsMovimentDeCaptura() || profunditat < -6))
		return avalua(t, color);

	ColorFitxa rival = (color == COLOR_BLANC) ? COLOR_NEGRE : COLOR_BLANC;
	int millor = -INFINIT;
	for (const Moviment& mov : moviments)
	{
		Tauler fill = t;
		fill.executaMoviment(mov);
		int puntuacio = -negamax(fill, rival, profunditat - 1, -beta, -alfa);
		if (puntuacio > millor) millor = puntuacio;
		if (millor > alfa) alfa = millor;
		if (alfa >= beta)
			break;
	}
	return millor;
}

void Joc::jugaOrdinador()
{
	vector<Moviment> moviments = m_tauler.getMovimentsColor(m_tornActual);
	if (moviments.empty())
	{
		comprovaFinalPartida();
		return;
	}

	ColorFitxa rival = (m_tornActual == COLOR_BLANC) ? COLOR_NEGRE : COLOR_BLANC;
	vector<int> millors;
	int millorPuntuacio = -INFINIT;
	for (size_t i = 0; i < moviments.size(); ++i)
	{
		int puntuacio = 0;
		if (moviments.size() > 1)
		{
			Tauler fill = m_tauler;
			fill.executaMoviment(moviments[i]);
			puntuacio = -negamax(fill, rival, PROFUNDITAT_ORDINADOR - 1, -INFINIT, INFINIT);
		}
		if (puntuacio > millorPuntuacio)
		{
			millorPuntuacio = puntuacio;
			millors.clear();
		}
		if (puntuacio == millorPuntuacio)
			millors.push_back((int)i);
	}

	const Moviment triat = moviments[millors[rand() % millors.size()]];
	cout << "[ORDINADOR] Jugada:";
	for (int i = 0; i < triat.getNumPosicions(); ++i)
		cout << " " << triat.getPosicio(i).toString();
	cout << " (valoracio " << millorPuntuacio << ")" << endl;
	executaJugada(triat);
}

// Clic sobre una casella del tauler (nomes quan li toca jugar a una persona)
void Joc::gestionaClic(int fila, int col)
{
	Posicio clicada(fila, col);
	const Fitxa& fitxaClicada = m_tauler.getFitxa(clicada);

	if (fitxaClicada.getTipus() != TIPUS_EMPTY && fitxaClicada.getColor() == m_tornActual)
	{
		m_filaSeleccionada = fila;
		m_colSeleccionada = col;
		m_fitxaSeleccionada = true;
	}
	else if (m_fitxaSeleccionada)
	{
		const Fitxa& seleccionada = m_tauler.getFitxa(Posicio(m_filaSeleccionada, m_colSeleccionada));
		for (int i = 0; i < seleccionada.getNumMovimentsValids(); ++i)
		{
			if (seleccionada.getMovimentValid(i).getPosicioFinal() == clicada)
			{
				Moviment mov = seleccionada.getMovimentValid(i); // copia abans de modificar el tauler
				executaJugada(mov);
				break;
			}
		}
	}
}

bool Joc::actualitza(int mousePosX, int mousePosY, bool mouseStatus)
{
	// Un "clic" es el moment en que es prem el boto (no mentre es mante premut)
	bool clic = mouseStatus && !m_clicAnterior;
	m_clicAnterior = mouseStatus;

	// Important Primer mostrar el fons sino el fons tapara tauler.
	GraphicManager::getInstance()->drawSprite(GRAFIC_FONS, 0, 0);
	GraphicManager::getInstance()->drawSprite(GRAFIC_TAULER, POS_X_TAULER, POS_Y_TAULER);
	m_tauler.visualitza();

	// Indicador posMouse
	int posTextX = POS_X_TAULER;
	int posTextY = POS_Y_TAULER + (ALCADA_CASELLA * NUM_FILES_TAULER) + 130;
	string title = "Mouse Cursor";
	string msg = "PosX: " + to_string(mousePosX) + ", PosY: " + to_string(mousePosY);
	GraphicManager::getInstance()->drawFont(FONT_GREEN_30, posTextX, posTextY - 20, 0.8, title);
	GraphicManager::getInstance()->drawFont(FONT_WHITE_30, posTextX, posTextY + 5, 0.8, msg);

	// Indicador torn / estat
	string torn;
	if (m_mode == MODE_JOC_REPLAY)
		torn = (m_cuaReplay.empty() ? "Replay: final de la partida" : "Replay: clic per avancar");
	else if (m_acabat)
		torn = m_missatgeFinal + " (ESC per sortir)";
	else if (m_mode == MODE_JOC_ORDINADOR && m_tornActual == COLOR_NEGRE)
		torn = "Torn: ORDINADOR pensant...";
	else
		torn = (m_tornActual == COLOR_BLANC) ? "Torn: BLANQUES" : "Torn: NEGRES";
	GraphicManager::getInstance()->drawFont(FONT_GREEN_30, posTextX, posTextY + 40, 0.8, torn);

	if (m_mode == MODE_JOC_REPLAY)
	{
		if (clic && !m_cuaReplay.empty())
		{
			Moviment mov = m_cuaReplay.getMovFront();
			m_cuaReplay.pop();
			if (!m_tauler.executaMoviment(mov))
				cout << "[ERROR] Replay: moviment no aplicable (origen buit)" << endl;
		}
		return false;
	}

	if (!m_acabat)
	{
		bool tornHuma = (m_mode == MODE_JOC_NORMAL || m_tornActual == COLOR_BLANC);
		if (tornHuma)
		{
			bool dinsTauler = (mousePosX >= POS_X_TAULER + CASELLA_INICIAL_X &&
				mousePosY >= POS_Y_TAULER + CASELLA_INICIAL_Y &&
				mousePosX < POS_X_TAULER + CASELLA_INICIAL_X + NUM_COLS_TAULER * AMPLADA_CASELLA &&
				mousePosY < POS_Y_TAULER + CASELLA_INICIAL_Y + NUM_FILES_TAULER * ALCADA_CASELLA);
			if (clic && dinsTauler)
			{
				int col = (mousePosX - (POS_X_TAULER + CASELLA_INICIAL_X)) / AMPLADA_CASELLA;
				int fila = (mousePosY - (POS_Y_TAULER + CASELLA_INICIAL_Y)) / ALCADA_CASELLA;
				gestionaClic(fila, col);
			}
		}
		else if (++m_esperaOrdinador >= FRAMES_ESPERA_ORDINADOR)
		{
			// El missatge "pensant" ja s'ha dibuixat en aquest frame; ara calculem la jugada
			jugaOrdinador();
		}
	}

	// Fitxa seleccionada i moviments possibles
	if (m_fitxaSeleccionada && !m_acabat)
	{
		Posicio posActual(m_filaSeleccionada, m_colSeleccionada);
		const Fitxa& fitxa = m_tauler.getFitxa(posActual);

		if (fitxa.getTipus() == TIPUS_EMPTY)
			m_fitxaSeleccionada = false;
		else
		{
			int posX = POS_X_TAULER + CASELLA_INICIAL_X + m_colSeleccionada * AMPLADA_CASELLA;
			int posY = POS_Y_TAULER + CASELLA_INICIAL_Y + m_filaSeleccionada * ALCADA_CASELLA;

			if (fitxa.getColor() == COLOR_NEGRE)
				GraphicManager::getInstance()->drawSprite(
					fitxa.getTipus() == TIPUS_DAMA ? GRAFIC_DAMA_NEGRA : GRAFIC_FITXA_NEGRA, posX, posY);
			else
				GraphicManager::getInstance()->drawSprite(
					fitxa.getTipus() == TIPUS_DAMA ? GRAFIC_DAMA_BLANCA : GRAFIC_FITXA_BLANCA, posX, posY);

			for (int i = 0; i < fitxa.getNumMovimentsValids(); ++i)
			{
				Posicio desti = fitxa.getMovimentValid(i).getPosicioFinal();
				int x = POS_X_TAULER + CASELLA_INICIAL_X + desti.getColumna() * AMPLADA_CASELLA;
				int y = POS_Y_TAULER + CASELLA_INICIAL_Y + desti.getFila() * ALCADA_CASELLA;
				GraphicManager::getInstance()->drawSprite(GRAFIC_POSICIO_VALIDA, x, y);
			}
		}
	}
	return false;
}

void Joc::finalitza()
{

}
