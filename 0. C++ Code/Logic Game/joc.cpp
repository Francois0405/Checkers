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

// --- Auxiliars de dibuix per al menu i les normes ---
namespace
{
struct RectBtn
{
    int x;
    int y;
    int w;
    int h;

    bool conte(int px, int py) const
    {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

} // namespace

int Joc::comptaMovimentsReplay(const string& nomFitxer) const
{
    ifstream fitxer(nomFitxer);
    if (!fitxer.is_open())
        return 0;
    int comptador = 0;
    string linia;
    while (getline(fitxer, linia))
    {
        istringstream ss(linia);
        string a, b;
        if (ss >> a >> b)
            ++comptador;
    }
    return comptador;
}

void Joc::dibuixaMenu(int mousePosX, int mousePosY, bool clic)
{
    GraphicManager* gm = GraphicManager::getInstance();
    SDL_Renderer* renderer = g_Video.renderer;
    SDL_SetRenderDrawColor(renderer, 32, 32, 32, 255);
    SDL_RenderClear(renderer);

    gm->drawFont(FONT_WHITE_30, 95.0f, 150.0f, 1.0f, "Joc de dames");
    SDL_SetRenderDrawColor(renderer, 115, 115, 115, 255);
    SDL_RenderDrawLine(renderer, 95, 205, 655, 205);

    struct OpcioMenu
    {
        ModeJoc mode;
        RectBtn rect;
        string titol;
    };

    const OpcioMenu opcions[3] = {
        { MODE_JOC_NORMAL, { 95, 270, 560, 55 },
          "1. Jugar contra un adversari" },
        { MODE_JOC_REPLAY, { 95, 345, 560, 55 },
          "2. Veure l'ultima partida" },
        { MODE_JOC_ORDINADOR, { 95, 420, 560, 55 },
          "3. Jugar contra l'ordinador" }
    };

    for (const OpcioMenu& op : opcions)
    {
        bool hover = op.rect.conte(mousePosX, mousePosY);
        gm->drawFont(FONT_WHITE_30, 110.0f, (float)op.rect.y + 12.0f, 0.78f,
                     string(hover ? ">  " : "   ") + op.titol);
        if (clic && hover)
        {
            m_mode = op.mode;
            if (m_mode == MODE_JOC_REPLAY)
            {
                m_fitxerReplay = FITXER_PARTIDA_PER_DEFECTE;
                m_numMovimentsReplay = comptaMovimentsReplay(m_fitxerReplay);
            }
            m_estat = ESTAT_NORMES;
            return;
        }
    }

    SDL_SetRenderDrawColor(renderer, 115, 115, 115, 255);
    SDL_RenderDrawLine(renderer, 95, 510, 655, 510);
    gm->drawFont(FONT_WHITE_30, 95.0f, 535.0f, 0.58f, "Fes clic en una opcio per triar.");
    gm->drawFont(FONT_WHITE_30, 95.0f, 575.0f, 0.58f, "Esc: sortir");
}

void Joc::dibuixaNormes(int mousePosX, int mousePosY, bool clic)
{
    GraphicManager* gm = GraphicManager::getInstance();
    SDL_Renderer* renderer = g_Video.renderer;
    SDL_SetRenderDrawColor(renderer, 32, 32, 32, 255);
    SDL_RenderClear(renderer);

    const bool esReplay = (m_mode == MODE_JOC_REPLAY);
    gm->drawFont(FONT_WHITE_30, 95.0f, 55.0f, 0.95f,
                 esReplay ? "Instruccions: replay" : "Instruccions");

    string subtitolMode = "Mode: 2 jugadors (adversari local)";
    if (m_mode == MODE_JOC_ORDINADOR)
        subtitolMode = "Mode: Contra l'ordinador (tu portes les blanques)";
    else if (esReplay)
        subtitolMode = "Mode: Reproduccio d'una partida desada";
    gm->drawFont(FONT_WHITE_30, 95.0f, 100.0f, 0.58f, subtitolMode);
    SDL_SetRenderDrawColor(renderer, 115, 115, 115, 255);
    SDL_RenderDrawLine(renderer, 95, 135, 655, 135);

    int y = 165;
    auto dibuixaBloc = [&](const string& titol, const vector<string>& linies)
    {
        gm->drawFont(FONT_WHITE_30, 95.0f, (float)y, 0.62f, titol);
        y += 27;
        for (const string& linia : linies)
        {
            gm->drawFont(FONT_WHITE_30, 115.0f, (float)y, 0.52f, linia);
            y += 23;
        }
        y += 12;
    };
    if (!esReplay)
    {
        vector<string> liniesTorns = {
            "Blanques (O) comencen, despres negres (X)."
        };
        if (m_mode == MODE_JOC_ORDINADOR)
            liniesTorns.push_back("Tu jugues amb les blanques; l'ordinador amb les negres.");

        dibuixaBloc("Torns", liniesTorns);
        dibuixaBloc("Moviments", {
            "Fitxes normals: diagonal endavant (nomes capturen endavant).",
            "Dames: qualsevol diagonal i distancia.",
            "Les caselles verdes indiquen les destinacions possibles."
        });
        dibuixaBloc("Captures", {
            "Si pots capturar, has de fer-ho. Completa tota la sequencia",
            "i tria una de les captures que mengi mes fitxes."
        });
        dibuixaBloc("Final", {
            "Arriba al final del tauler per convertir-te en dama.",
            "Guanyes menjant totes les fitxes rivals o bloquejant-les.",
            "Taules despres de " + to_string(MAX_JUGADES_SENSE_PROGRES) + " jugades sense captures",
            "ni moviments de fitxes normals."
        });
        dibuixaBloc("Controls", {
            "Clic: selecciona i mou.   Esc: surt del joc.",
            string("La partida es desa a ") + FITXER_PARTIDA_PER_DEFECTE + "."
        });
    }
    else
    {
        dibuixaBloc("Partida desada", {
            string("Arxiu carregat: ") + m_fitxerReplay,
            "Contindra els moviments de l'ultima partida jugada."
        });
        if (m_numMovimentsReplay > 0)
            gm->drawFont(FONT_WHITE_30, 115.0f, (float)(y - 8), 0.52f,
                         "Estat: llesta (" + to_string(m_numMovimentsReplay) + " moviments)");
        else
            gm->drawFont(FONT_WHITE_30, 115.0f, (float)(y - 8), 0.52f,
                         "Estat: fitxer buit o no trobat");
        y += 28;

        dibuixaBloc("Reproduccio", {
            "Cada clic avancara un moviment de la partida.",
            "Les fitxes es mouran automaticament seguint l'ordre."
        });
        dibuixaBloc("Controls", {
            "Clic: avancar al seguent moviment.",
            "Esc: sortir del mode replay."
        });
    }

    SDL_SetRenderDrawColor(renderer, 115, 115, 115, 255);
    SDL_RenderDrawLine(renderer, 95, 675, 655, 675);

    const RectBtn btnTornar{ 95, 700, 160, 55 };
    const RectBtn btnAcceptar{ 285, 700, 370, 55 };
    bool hoverTornar = btnTornar.conte(mousePosX, mousePosY);
    bool hoverAcceptar = btnAcceptar.conte(mousePosX, mousePosY);

    gm->drawFont(FONT_WHITE_30, 110.0f, 715.0f, 0.62f,
                 string(hoverTornar ? ">  " : "   ") + "Tornar");
    gm->drawFont(FONT_WHITE_30, 300.0f, 715.0f, 0.62f,
                 string(hoverAcceptar ? ">  " : "   ") +
                 (esReplay ? "Comencar replay" : "Comencar partida"));

    bool enterPremut = Keyboard_GetKeyTrg(KEYBOARD_RETURN) || Keyboard_GetKeyTrg(KEYBOARD_KEYPAD_ENTER);
    if (enterPremut || (clic && hoverAcceptar))
    {
        inicialitza(m_mode, "data/Games/tauler_inicial.txt", m_fitxerReplay);
    }
    else if (clic && hoverTornar)
    {
        m_estat = ESTAT_MENU;
    }
}

void Joc::inicialitza(ModeJoc mode, const string& nomFitxerTauler, const string& nomFitxerMoviments)
{
	srand((unsigned)time(nullptr));
	m_estat = ESTAT_JUGANT;
	m_mode = mode;
	m_acabat = false;
	m_missatgeFinal.clear();
	m_tornActual = COLOR_BLANC;
	m_fitxaSeleccionada = false;
	m_jugadesSenseProgres = 0;
	m_esperaOrdinador = 0;
	while (!m_cuaReplay.empty())
		m_cuaReplay.pop();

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

	if (m_estat == ESTAT_MENU)
	{
		dibuixaMenu(mousePosX, mousePosY, clic);
		return false;
	}
	if (m_estat == ESTAT_NORMES)
	{
		dibuixaNormes(mousePosX, mousePosY, clic);
		return false;
	}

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
	if (m_acabat && !m_missatgeFinal.empty())
		torn = m_missatgeFinal + " (ESC per sortir)";
	else if (m_mode == MODE_JOC_REPLAY)
		torn = (m_cuaReplay.empty() ? "Replay: final de la partida" : "Replay: clic per avancar");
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
