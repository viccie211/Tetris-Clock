/* ****************************************************************
 * Klokje 24. De inmiddels best wel gelukte TETRIS klok.
 * Niet alleen een klok, maar je kunt er ook het spel mee spelen.
 * Met een matrix van 16x32. LOLIN D32 PRO, maar dat is standaard.
 * Inmiddels versie 1.5.
 * ****************************************************************
 */

#include "time.h"
#include <Adafruit_NeoMatrix.h>
#include <Wire.h>
#include "RTClib.h"
#include <Preferences.h>

/* Parameters voor de LEDmatrix */
const int MATRIX_X = 32;
const int MATRIX_Y = 16;
const int NUMLEDS = MATRIX_X * MATRIX_Y;

/* KLOKMODUS of GAMEMODUS */
const int MM_KLOKMODUS = 1;
const int MM_VERTICALEMODUS = 2;
const int MM_GAMEMODUS = 3;

/* CijferKleuren */
const int WK_UIT = 0;
const int WK_ROOD = 1;
const int WK_GROEN = 2;
const int WK_BLAUW = 3;
const int WK_GEEL = 4;
const int WK_CYAAN = 5;
const int WK_MAGENTA = 6;
const int WK_ORANJE = 7;
const int WK_WIT = 8;

const int VAKJE_NOG_NIET = 0;
const int VAKJE_VERBODEN = -1;
const int VAKJE_AAN = 1;
const int NC = 99;
const int NM = 98;

/* Hoe vaak kleuren te wisselen */
const int WISSELNIET = 0;
const int WISSELUUR = 1;
const int WISSELDAG = 2;
const int WISSELMAAND = 3;

/* Kleurenmodi */
const int KM_BLOKJESWAARDE = 1;
const int KM_BLOK_DAN_MONO = 2;
const int KM_RND_BLOKKLEUR = 3;
const int KM_RND_DAN_MONO = 4;
const int KM_VOLGORDELIJK = 5;
const int KM_VOLG_DAN_MONO = 6;
const int KM_BLOK_WISSEL = 7;
const int KM_BLW_DAN_MONO = 8;
const int KM_METEEN_MONO = 9;
const int MAX_KLEUREN_MODI = 9;

/* ***************************************************/
/* Alle keuze instellingen zitten hier. Hier dus !!! */
const int Bright_Day = 40;
const int Bright_DawnDusk = 30;
const int Bright_Night = 10;
const int Dawn_Begins_Hour = 6;
const int Day_Begins_Hour = 8;
const int Dusk_Begins_Hour = 19;
const int Night_Begins_Hour = 23;

/* ******************************************************************************************************************** */
/* Pincontrol, let op dat we pins 21 en 22 gebruiken voor I2C                                                           */
/* ******************************************************************************************************************** */
const int RX2_PIN = 18;  // Omdat de I2C op 21 zit
const int TX2_PIN = 19;  // Omdat de I2C op 22 zit
const int ROTARY_KEY = 26;
const int ROTARY_S1 = 25;
const int ROTARY_S2 = 27;
const int LED_PIN = 13;
const int statusLED = 5;
const int SWITCH_1_PIN = 14;
const int SWITCH_2_PIN = 12;
const int PUSHB_UP_PIN = 4;
const int PUSHB_DOWN_PIN = 33;
const int PUSHB_LEFT_PIN = 15;
const int PUSHB_RIGHT_PIN = 2;

/* Nodig voor het uitlezen van de tijd uti de GPS module */
const long gmtOffset = +1;       /* tijdzone GMT +1 uur */
const long zomertijdOffset = +1; /* zomertijd + 1 uur */
unsigned long stopGpsProberen;
int duurGpsPoging = 5000;
unsigned long vorigeVerversing = 0;
unsigned long ververs_start = 2 * 60 * 1000; /* dus iedere 2 minuten */
unsigned long ververs_vaak = ververs_start;
unsigned long ververs_zomertijd = 30 * 60 * 1000;    /* dus iedere 30 minuten */
unsigned long ververs_normaal = 36 * 60 * 60 * 1000; /* dus iedere 36 uur */
unsigned long verversIedere = ververs_vaak;
int vorigeTimeSeconds = -1;
int vorigeTimeMinutes = -1;
int secKnip = -1;

/* We hebben een aantal strings nodig om de data te kunnen inlezen */
/* Dit moeten globale variabelen zijn, anders werkt het parsen niet goed */
String gpsInputData = "";  /* Input buffer voor een regel die we uit de GPS module ontvangen, om deze te kunnen parsen  */
String gpsTimeString = ""; /* Zodra we een stukje tijd hebben kunnen vinden in de GPS-regel, slaan we die hierin op     */
String gpsDateString = ""; /* Deze is voor de aangetroffen datum, die we nodig hebben voor het bepalen van de zomertijd */

/* Rotary encoder */
boolean rKey = false;
boolean rS1 = false;
boolean rS2 = false;
boolean vKey = false;
boolean vS1 = false;
boolean vS2 = false;

/* Globale tijdvariabelen */
int gpsYear = 19;
int timeYear = 19;
int gpsMonth = 0;
int timeMonth = 0;
int gpsDay = 0;
int timeDay = 0;
int gpsWeekday = 0;
int timeWeekday = 0;
int gpsHour = 0;
int timeHour = 0;
int gpsMinutes = 0;
int timeMinutes = 0;
int gpsSeconds = 0;
int timeSeconds = 0;
int h10 = -1;
int vorige_h10 = -2;
int h1 = -1;
int vorige_h1 = -2;
int m10 = -1;
int vorige_m10 = -2;
int m1 = -1;
int vorige_m1 = -2;

/* Om de highscore op de EEPROM op te slaan */
Preferences storeddata;

/* Globale variabelen en arrays */
int Brightness = Bright_Day;
boolean eerstekeer = false;
boolean refreshNuNodig = false;
int cijferKleur = WK_ORANJE;
int DubbelePuntKleur = WK_ROOD;
int VORIGE_MODUS = 0;
int HOOFDMODUS = 0;
const int CIJFERHOOGTE = 10;
const int CIJFERBREEDTE = 6;
const int AANTALCIJFERS = 13;
const int LETTER_L = 10;
const int LETTER_E = 11;
const int LETTER_N = 12;
int GETAL[AANTALCIJFERS][CIJFERBREEDTE][CIJFERHOOGTE];
boolean TOONDUBBELEPUNT = true;
int KleurenModus = KM_BLOKJESWAARDE;
int KleurWissel = WISSELUUR;

/* Tetrisblokjes */
const int AANTALBLOKJES = 8;
const int TLEEG = 0;
const int TI = 1;
const int TJ = 2;
const int TL = 3;
const int TO = 4;
const int TS = 5;
const int TT = 6;
const int TZ = 7;
const int AANTALDRAAI = 4; /* 0, 90, 180 of 270 graden */
const int DR000 = 0;
const int DR090 = 1;
const int DR180 = 2;
const int DR270 = 3;
const int VAKJES_TETRIS = 4; /* Ieder Tetris blokje heeft 4 vakjes */
const int XY = 2;            /* Hetzij de X, hetzij de Y */

/* Color FadeOut */
const bool LAAG_ONDER = false;
const bool LAAG_BOVEN = true;
int fadeOutStep = 0;
unsigned long fadeStart = 0;
boolean fadeColor = false;
boolean fadeLaag = LAAG_ONDER;

/* De definitie van de Tetris blokjes, zijnde I, J, L, O, S, T en Z */
/* Ieder blokje bestaat uit 4 vakjes, waarbij vakje 0 altijd XY-coordinaten (0,0) heeft. */
/* De drie andere vakjes worden hier gepositioneerd ten opzichte van vakje 0 */
/* Totaal heb je dus 8 coördinatencijfers per Tetris blokje, dus 4 keer (x,y) */
/* En dan doen we vier keer, want die blokjes kun je natuurlijk ook nog draaien */
/* Bij de rotaties die niet van belang zijn, staat er NM. Die rotaties doen NIET MEE. */

int tetrisBlokje[AANTALBLOKJES][AANTALDRAAI][VAKJES_TETRIS][XY] = {
  { { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM } },  // dummy, leeg
  { { 0, 0, 0, 1, 0, 2, 0, -1 }, { 0, 0, 1, 0, 2, 0, -1, 0 }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM } },                // de I op 270 graden
  { { 0, 0, -1, 0, 0, 1, 0, 2 }, { 0, 0, 1, 0, 2, 0, 0, 1 }, { 0, 0, 1, 0, 0, -1, 0, -2 }, { 0, 0, -1, 0, -2, 0, 0, -1 } },                            // de J op 270 graden
  { { 0, 0, 1, 0, 0, 1, 0, 2 }, { 0, 0, 0, -1, 1, 0, 2, 0 }, { 0, 0, -1, 0, 0, -1, 0, -2 }, { 0, 0, 0, 1, -1, 0, -2, 0 } },                            // de L op 270 graden
  { { 0, 0, 0, 1, 1, 0, 1, 1 }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM } },          // de O op 270 graden
  { { 0, 0, -1, 0, 0, 1, 1, 1 }, { 0, 0, 0, 1, 1, 0, 1, -1 }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM } },                // de S op 270 graden
  { { 0, 0, 0, -1, 0, 1, 1, 0 }, { 0, 0, -1, 0, 0, -1, 1, 0 }, { 0, 0, -1, 0, 0, 1, 0, -1 }, { 0, 0, -1, 0, 0, 1, 1, 0 } },                            // de T op 270 graden
  { { 0, 0, 0, 1, -1, 1, 1, 0 }, { 0, 0, 0, -1, 1, 0, 1, 1 }, { NM, NM, NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM, NM, NM } }
};  // de Z op 270 graden

/* De onderstaande tabel geeft aan waar er iets ONDER een blokje MOET zitten, omdat er anders gaten vallen */
/* Ieder regel bevat daarvoor de Y waarden die horen bij X=-2, X=-1, X=0, X=1, X=2 en X=3 */
/* Onder een liggende I (coördinaten (0,0)(1,0)(2,0)(3,0)) moeten de vakjes met X=0 t/m 3 in de rij daaronder gevuld zijn.
/* Dat geef in deze tabel (met X=-2 t/m X=+3) respectievelijk de waarden NC, NC, -1, -1, -1, -1 */
/* Bij een staande I (coördinaten (0,0)(0,1)(0,2)(0,3)) hoeft alleen het vakje onder X=0 te zijn gevuld */
/* Dus in deze notering: NC, NC, -1, NC, NC, NC. Daarbij betekent NC uiteraard dat er géén voorwaarde geldt.
/* En NM betekent: deze doet niet helemaal mee */

int tetrisControle[AANTALBLOKJES][AANTALDRAAI][CIJFERBREEDTE] = {
  { { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM } },  // dummy, leeg
  { { NC, NC, -2, NC, NC, NC }, { NC, -1, -1, -1, -1, NC }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM } },  // de I op 270 graden
  { { NC, -1, -1, NC, NC, NC }, { NC, NC, -1, -1, -1, NC }, { NC, NC, -3, -1, NC, NC }, { -1, -1, -2, NC, NC, NC } },  // de J op 270 graden
  { { NC, NC, -1, -1, NC, NC }, { NC, NC, -2, -1, -1, NC }, { NC, -1, -3, NC, NC, NC }, { -1, -1, -1, NC, NC, NC } },  // de L op 270 graden
  { { NC, NC, -1, -1, NC, NC }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM } },  // de O op 270 graden
  { { NC, -1, -1, 0, NC, NC }, { NC, NC, -1, -2, NC, NC }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM } },   // de S op 270 graden
  { { NC, NC, -2, -1, NC, NC }, { NC, -1, -2, -1, NC, NC }, { NC, -1, -2, NC, NC, NC }, { NC, -1, -1, -1, NC, NC } },  // de T op 270 graden
  { { NC, 0, -1, -1, NC, NC }, { NC, NC, -2, -1, NC, NC }, { NM, NM, NM, NM, NM, NM }, { NM, NM, NM, NM, NM, NM } }
};  // de Z op 270 graden

int guidelineColorMap[AANTALBLOKJES] = { WK_UIT, WK_CYAAN, WK_ORANJE, WK_BLAUW, WK_GEEL, WK_GROEN, WK_MAGENTA, WK_ROOD };
/* ********************************************************************************** */
/* Constanten en variabelen voor het vinden van mogelijke oplossingen                 */
/* ********************************************************************************** */
/* De belangrijkste daarvan is de OplossingArray, afgekort OPL */
/* Deze array heeft drie dimensies:
- welk getal willen we maken
- de hoeveelste oplossing is dit voor dat betreffende getal
- en welke stap in die oplossing is dit
In die oplossing gaat het vervolgens om vier elementen:
- welk Tetris blokje is het (I, J, L, O, S T of Z)
- hoeveel gedraaid? 0, 90, 180 of 270 graden
- op welke X coordinaat moet het blokje terechtkomen
- op welke Y coordinaat moet het blokje terechtkomen */
/* Ook belangrijk, oplossing 0 is hierbij de standaard oplossing, oplossing 1 t/m 4 zijn de berekende oplossingen */

const int AANTALOPLOSSINGEN = 5;
const int AANTALSTAPPEN = 14;
const int STANDAARDOPLOSSING = 0;
unsigned long timeOutMillis = 0;
unsigned long startRekenen = 0;
boolean CIJFERS_VALLEN = false;
boolean LEON_GOGO = false;
boolean POSITIE_OPGELOST[5] = { false, false, false, false, false };
struct oplossingData {
  int blokje;
  int draai;
  int xcoord;
  int ycoord;
  int valDraai;
  int valXnu;
};
oplossingData OPL[AANTALCIJFERS][AANTALOPLOSSINGEN][AANTALSTAPPEN];
oplossingData EVALUEER_OPL[AANTALSTAPPEN];
int EVALUEERGETAL[CIJFERBREEDTE][CIJFERHOOGTE];
int OPLOS_STAPPEN[AANTALCIJFERS] = { 12, 6, 11, 10, 8, 11, 12, 7, 13, 12, 7, 10, 11 };

/* ********************************************************************************** */
/* Constanten en variabelen voor de GAME modus                                        */
/* ********************************************************************************** */
/* Let op, in de GAME modus in het scherm 90 graden gekanteld, */
/* Om niet de hele tijd X en Y te verwarren, hebben we het in de GÃME modus over hoogte en breedte */

const int GAME_INPUT_NONE = 0;
const int GAME_INPUT_LEFT = 1;
const int GAME_INPUT_RIGHT = 2;
const int GAME_INPUT_TURN = 3;
const int GAME_INPUT_DROP = 4;
int gameInput = GAME_INPUT_NONE;
unsigned long nextInputPossible = 0;
const int MAXHOOGTE = 25;
const int MAXBREEDTE = 14;
int GEVULDE_GAME_MATRIX[MAXHOOGTE][MAXBREEDTE]; /* en die is dan gevuld met de KLEUR van het vakje */
unsigned long gameInitSnelheid = 400;
unsigned long gameZakSnelheid = gameInitSnelheid;
unsigned long gameTijdOmTeZakken = 0;
boolean gameZettenMogelijk = true;
unsigned long gameProbeerTimeOut = 0;
const boolean zonderH = true;
const boolean metHigh = false;
struct gameBlokje {
  int blokje;
  int draai;
  int hoogte;
  int breedte;
  int kleur;
};
gameBlokje vallendBlokje;
int gameScore = 0;
int highScore;
bool SCORECIJFERS[10][5][3] = { { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },    // dit is de 0
                                { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },    // dit is de 1
                                { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 } },    // dit is de 2
                                { { 1, 1, 1 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },    // dit is de 3
                                { { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },    // dit is de 4
                                { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },    // dit is de 5
                                { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },    // dit is de 6
                                { { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },    // dit is de 7
                                { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },    // dit is de 8
                                { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } } };  // dit is de 9

/* ********************************************************************************** */
/* DE VOLGENDE REGELS ZIJN SPECIFIEK VOOR DEZE KLOK                                   */
/* ********************************************************************************** */
/* En dan nog wat dingen definiëren t.b.v. handige libraries die we gebruiken         */
/* ********************************************************************************** */

/* Adafruit_NeoMaxtrix. */
Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(16, 16, 2, 1, LED_PIN, NEO_MATRIX_TOP + NEO_MATRIX_LEFT + NEO_MATRIX_ROWS + NEO_MATRIX_ZIGZAG + NEO_TILE_TOP + NEO_TILE_LEFT + NEO_TILE_PROGRESSIVE, NEO_GRB + NEO_KHZ800);

/* Real Time Clock module, standaard via de I2C bus, dus pins 21 en 22 */
RTC_DS3231 rtc;  // voor de RTC

/* ********************************************************************************** */
/* Vooraf vullen van arrays voor de tetrisblokjes en mogelijke oplossingen            */
/* ********************************************************************************** */

void vulBasisGetallen(int HOE) {
  Serial.println("Vul basis getallen");
  /* Basis getallen vullen, naar keuze AAN of NOG UIT */
  /* Eerst geven we ALLE vakjes die waarde, daarna vlakken we de verboden vakjes per cijfer uit */
  /* Alleen bij de 7 doen we dat net even anders */
  int ig, ih, ib;
  for (ig = 0; ig < AANTALCIJFERS; ig++) {
    for (ih = 0; ih < CIJFERHOOGTE; ih++) {
      for (ib = 0; ib < CIJFERBREEDTE; ib++) {
        GETAL[ig][ib][ih] = HOE;
      }
    }
  }
  ig = 0;
  for (ih = 2; ih < 8; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 1;
  for (ih = 0; ih < 10; ih++) {
    GETAL[ig][0][ih] = VAKJE_VERBODEN;
  }
  for (ih = 1; ih < 8; ih++) {
    GETAL[ig][1][ih] = VAKJE_VERBODEN;
  }
  for (ih = 1; ih < 10; ih++) {
    GETAL[ig][4][ih] = VAKJE_VERBODEN;
  }
  for (ih = 0; ih < 10; ih++) {
    GETAL[ig][5][ih] = VAKJE_VERBODEN;
  }
  ig = 2;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 3;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 4; ih < 6; ih++) {
    for (ib = 0; ib < 2; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 4;
  for (ih = 0; ih < 4; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 10; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 8; ih < 10; ih++) {
    for (ib = 4; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 5;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 6;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 7;
  for (ih = 0; ih < 10; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 4; ih < 6; ih++) {
    GETAL[ig][3][ih] = HOE;
  }
  for (ih = 8; ih < 10; ih++) {
    for (ib = 1; ib < 4; ib++) {
      GETAL[ig][ib][ih] = HOE;
    }
  }
  ig = 8;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 9;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 0; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 10;
  for (ih = 2; ih < 10; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 11;
  for (ih = 2; ih < 4; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 4; ih < 6; ih++) {
    for (ib = 4; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  for (ih = 6; ih < 8; ih++) {
    for (ib = 2; ib < 6; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  ig = 12;
  for (ih = 0; ih < 8; ih++) {
    for (ib = 2; ib < 4; ib++) {
      GETAL[ig][ib][ih] = VAKJE_VERBODEN;
    }
  }
  Serial.println("Vul basis getallen, klaar");
}

void vulOplossingArray() {
  /* Deze array heeft drie dimensies:
  - welk getal willen we maken
  - de hoeveelste oplossing is dit voor dat betreffende getal
  - en welke stap in die oplossing is dit
  In die oplossing gaat het vervolgens om vier elementen:
  - welk Tetris blokje is het (I, J, L, O, S T of Z)
  - hoeveel gedraaid? 0, 90, 180 of 270 graden
  - op welke X coordinaat moet het blokje terechtkomen
  - op welke Y coordinaat moet het blokje terechtkomen
  */

  OPL[0][0][0] = { TI, DR090, 3, 0 };
  OPL[1][0][0] = { TI, DR090, 2, 0 };
  OPL[2][0][0] = { TI, DR090, 1, 0 };
  OPL[3][0][0] = { TI, DR090, 2, 0 };
  OPL[4][0][0] = { TO, DR000, 4, 0 };
  OPL[0][0][1] = { TL, DR000, 0, 0 };
  OPL[1][0][1] = { TO, DR000, 2, 1 };
  OPL[2][0][1] = { TO, DR000, 4, 0 };
  OPL[3][0][1] = { TL, DR090, 0, 1 };
  OPL[4][0][1] = { TJ, DR000, 5, 2 };
  OPL[0][0][2] = { TL, DR000, 1, 1 };
  OPL[1][0][2] = { TL, DR000, 2, 3 };
  OPL[2][0][2] = { TJ, DR090, 1, 1 };
  OPL[3][0][2] = { TJ, DR270, 5, 1 };
  OPL[4][0][2] = { TJ, DR270, 4, 4 };
  OPL[0][0][3] = { TL, DR270, 5, 1 };
  OPL[1][0][3] = { TI, DR000, 3, 5 };
  OPL[2][0][3] = { TI, DR000, 0, 2 };
  OPL[3][0][3] = { TO, DR000, 4, 2 };
  OPL[4][0][3] = { TL, DR270, 4, 5 };
  OPL[0][0][4] = { TT, DR000, 4, 3 };
  OPL[1][0][4] = { TJ, DR180, 2, 8 };
  OPL[2][0][4] = { TL, DR090, 1, 4 };
  OPL[3][0][4] = { TI, DR090, 3, 4 };
  OPL[4][0][4] = { TL, DR000, 0, 4 };
  OPL[0][0][5] = { TT, DR000, 0, 4 };
  OPL[1][0][5] = { TL, DR090, 1, 9 };
  OPL[2][0][5] = { TL, DR000, 4, 4 };
  OPL[3][0][5] = { TL, DR270, 4, 5 };
  OPL[4][0][5] = { TL, DR180, 5, 7 };
  OPL[0][0][6] = { TT, DR180, 1, 6 };
  OPL[1][0][6] = { -1, DR000, 0, 0 };
  OPL[2][0][6] = { TI, DR000, 5, 6 };
  OPL[3][0][6] = { TI, DR000, 5, 6 };
  OPL[4][0][6] = { TI, DR000, 1, 6 };
  OPL[0][0][7] = { TL, DR090, 0, 8 };
  OPL[1][0][7] = { -1, DR000, 0, 0 };
  OPL[2][0][7] = { TI, DR090, 1, 5 };
  OPL[3][0][7] = { TI, DR090, 1, 8 };
  OPL[4][0][7] = { TJ, DR180, 0, 9 };
  OPL[0][0][8] = { TS, DR090, 4, 5 };
  OPL[1][0][8] = { -1, DR000, 0, 0 };
  OPL[2][0][8] = { TJ, DR270, 4, 8 };
  OPL[3][0][8] = { TI, DR090, 1, 9 };
  OPL[4][0][8] = { -1, DR000, 0, 0 };
  OPL[0][0][9] = { TT, DR180, 5, 7 };
  OPL[1][0][9] = { -1, DR000, 0, 0 };
  OPL[2][0][9] = { TO, DR000, 0, 8 };
  OPL[3][0][9] = { TJ, DR180, 4, 9 };
  OPL[4][0][9] = { -1, DR000, 0, 0 };
  OPL[0][0][10] = { TS, DR000, 4, 8 };
  OPL[1][0][10] = { -1, DR000, 0, 0 };
  OPL[2][0][10] = { TI, DR090, 3, 9 };
  OPL[3][0][10] = { -1, DR000, 0, 0 };
  OPL[4][0][10] = { -1, DR000, 0, 0 };
  OPL[0][0][11] = { TI, DR090, 1, 9 };
  OPL[1][0][11] = { -1, DR000, 0, 0 };
  OPL[2][0][11] = { -1, DR000, 0, 0 };
  OPL[3][0][11] = { -1, DR000, 0, 0 };
  OPL[4][0][11] = { -1, DR000, 0, 0 };
  OPL[0][0][12] = { -1, DR000, 0, 0 };
  OPL[1][0][12] = { -1, DR000, 0, 0 };
  OPL[2][0][12] = { -1, DR000, 0, 0 };
  OPL[3][0][12] = { -1, DR000, 0, 0 };
  OPL[4][0][12] = { -1, DR000, 0, 0 };
  OPL[0][0][13] = { -1, DR000, 0, 0 };
  OPL[1][0][13] = { -1, DR000, 0, 0 };
  OPL[2][0][13] = { -1, DR000, 0, 0 };
  OPL[3][0][13] = { -1, DR000, 0, 0 };
  OPL[4][0][13] = { -1, DR000, 0, 0 };

  OPL[5][0][0] = { TI, DR090, 2, 0 };
  OPL[6][0][0] = { TJ, DR090, 0, 0 };
  OPL[7][0][0] = { TO, DR000, 4, 0 };
  OPL[8][0][0] = { TI, DR090, 3, 0 };
  OPL[9][0][0] = { TL, DR270, 3, 0 };
  OPL[5][0][1] = { TL, DR090, 0, 1 };
  OPL[6][0][1] = { TZ, DR000, 3, 0 };
  OPL[7][0][1] = { TL, DR180, 4, 4 };
  OPL[8][0][1] = { TL, DR270, 4, 1 };
  OPL[9][0][1] = { TO, DR000, 4, 0 };
  OPL[5][0][2] = { TJ, DR270, 5, 1 };
  OPL[6][0][2] = { TT, DR180, 1, 2 };
  OPL[7][0][2] = { TI, DR000, 5, 3 };
  OPL[8][0][2] = { TL, DR180, 5, 3 };
  OPL[9][0][2] = { TL, DR090, 0, 1 };
  OPL[5][0][3] = { TO, DR000, 4, 2 };
  OPL[6][0][3] = { TL, DR090, 0, 4 };
  OPL[7][0][3] = { TJ, DR000, 4, 5 };
  OPL[8][0][3] = { TO, DR000, 0, 0 };
  OPL[9][0][3] = { TJ, DR000, 5, 2 };
  OPL[5][0][4] = { TI, DR090, 2, 4 };
  OPL[6][0][4] = { TS, DR090, 4, 1 };
  OPL[7][0][4] = { TL, DR180, 5, 8 };
  OPL[8][0][4] = { TL, DR000, 0, 2 };
  OPL[9][0][4] = { TT, DR180, 4, 4 };
  OPL[5][0][5] = { TJ, DR270, 5, 5 };
  OPL[6][0][5] = { TT, DR180, 4, 4 };
  OPL[7][0][5] = { TJ, DR090, 1, 8 };
  OPL[8][0][5] = { TT, DR000, 1, 4 };
  OPL[9][0][5] = { TS, DR090, 4, 6 };
  OPL[5][0][6] = { TL, DR090, 0, 5 };
  OPL[6][0][6] = { TJ, DR090, 1, 5 };
  OPL[7][0][6] = { TI, DR090, 3, 9 };
  OPL[8][0][6] = { TZ, DR000, 3, 4 };
  OPL[9][0][6] = { TS, DR000, 2, 4 };
  OPL[5][0][7] = { TO, DR000, 0, 6 };
  OPL[6][0][7] = { TI, DR000, 0, 6 };
  OPL[7][0][7] = { -1, DR000, 0, 0 };
  OPL[8][0][7] = { TT, DR180, 5, 5 };
  OPL[9][0][7] = { TZ, DR090, 0, 5 };
  OPL[5][0][8] = { TJ, DR090, 0, 8 };
  OPL[6][0][8] = { TI, DR000, 5, 3 };
  OPL[7][0][8] = { -1, DR000, 0, 0 };
  OPL[8][0][8] = { TZ, DR090, 4, 7 };
  OPL[9][0][8] = { TT, DR000, 0, 7 };
  OPL[5][0][9] = { TL, DR270, 5, 8 };
  OPL[6][0][9] = { TO, DR000, 2, 8 };
  OPL[7][0][9] = { -1, DR000, 0, 0 };
  OPL[8][0][9] = { TS, DR000, 4, 8 };
  OPL[9][0][9] = { TZ, DR000, 1, 8 };
  OPL[5][0][10] = { TI, DR090, 2, 9 };
  OPL[6][0][10] = { TL, DR180, 1, 9 };
  OPL[7][0][10] = { -1, DR000, 0, 0 };
  OPL[8][0][10] = { TZ, DR090, 0, 6 };
  OPL[9][0][10] = { TJ, DR270, 5, 8 };
  OPL[5][0][11] = { -1, DR000, 0, 0 };
  OPL[6][0][11] = { TO, DR000, 4, 8 };
  OPL[7][0][11] = { -1, DR000, 0, 0 };
  OPL[8][0][11] = { TL, DR090, 0, 8 };
  OPL[9][0][11] = { TI, DR090, 3, 9 };
  OPL[5][0][12] = { -1, DR000, 0, 0 };
  OPL[6][0][12] = { -1, DR000, 0, 0 };
  OPL[7][0][12] = { -1, DR000, 0, 0 };
  OPL[8][0][12] = { TI, DR090, 1, 9 };
  OPL[9][0][12] = { -1, DR000, 0, 0 };
  OPL[5][0][13] = { -1, DR000, 0, 0 };
  OPL[6][0][13] = { -1, DR000, 0, 0 };
  OPL[7][0][13] = { -1, DR000, 0, 0 };
  OPL[8][0][13] = { -1, DR000, 0, 0 };
  OPL[9][0][13] = { -1, DR000, 0, 0 };

  OPL[LETTER_L][0][0] = { TI, DR000, 0, 1 };
  OPL[LETTER_E][0][0] = { TO, DR000, 4, 0 };
  OPL[LETTER_N][0][0] = { TJ, DR000, 5, 0 };
  OPL[LETTER_L][0][1] = { TO, DR000, 2, 0 };
  OPL[LETTER_E][0][1] = { TJ, DR000, 1, 0 };
  OPL[LETTER_N][0][1] = { TI, DR000, 0, 1 };
  OPL[LETTER_L][0][2] = { TO, DR000, 4, 0 };
  OPL[LETTER_E][0][2] = { TO, DR000, 2, 0 };
  OPL[LETTER_N][0][2] = { TI, DR000, 1, 1 };
  OPL[LETTER_L][0][3] = { TI, DR000, 1, 1 };
  OPL[LETTER_E][0][3] = { TI, DR000, 0, 2 };
  OPL[LETTER_N][0][3] = { TI, DR000, 4, 2 };
  OPL[LETTER_L][0][4] = { TI, DR000, 0, 5 };
  OPL[LETTER_E][0][4] = { TI, DR000, 0, 6 };
  OPL[LETTER_N][0][4] = { TL, DR000, 0, 4 };
  OPL[LETTER_L][0][5] = { TI, DR000, 1, 5 };
  OPL[LETTER_E][0][5] = { TI, DR000, 1, 4 };
  OPL[LETTER_N][0][5] = { TL, DR180, 5, 5 };
  OPL[LETTER_L][0][6] = { TO, DR000, 0, 8 };
  OPL[LETTER_E][0][6] = { TO, DR000, 2, 4 };
  OPL[LETTER_N][0][6] = { TL, DR000, 4, 6 };
  OPL[LETTER_L][0][7] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][7] = { TI, DR090, 3, 8 };
  OPL[LETTER_N][0][7] = { TL, DR180, 1, 7 };
  OPL[LETTER_L][0][8] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][8] = { TI, DR090, 3, 9 };
  OPL[LETTER_N][0][8] = { TI, DR090, 1, 8 };
  OPL[LETTER_L][0][9] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][9] = { TL, DR180, 1, 9 };
  OPL[LETTER_N][0][9] = { TL, DR180, 5, 9 };
  OPL[LETTER_L][0][10] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][10] = { -1, DR000, 0, 0 };
  OPL[LETTER_N][0][10] = { TI, DR090, 1, 9 };
  OPL[LETTER_L][0][11] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][11] = { -1, DR000, 0, 0 };
  OPL[LETTER_N][0][11] = { -1, DR000, 0, 0 };
  OPL[LETTER_L][0][12] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][12] = { -1, DR000, 0, 0 };
  OPL[LETTER_N][0][12] = { -1, DR000, 0, 0 };
  OPL[LETTER_L][0][13] = { -1, DR000, 0, 0 };
  OPL[LETTER_E][0][13] = { -1, DR000, 0, 0 };
  OPL[LETTER_N][0][13] = { -1, DR000, 0, 0 };

  for (int gg = 0; gg < AANTALCIJFERS; gg++) {
    for (int ss = 0; ss < AANTALSTAPPEN; ss++) {
      OPL[gg][0][ss].valDraai == OPL[gg][0][ss].draai;
      OPL[gg][0][ss].valXnu == OPL[gg][0][ss].xcoord;
    }
  }
}

/* ********************************************************************************** */
/* De setup en loop procedures die je in ieder programma hebt                         */
/* ********************************************************************************** */
void setup(void) {
  delay(2000);
  Serial.begin(115200);
  delay(2000);
  Serial.println(" ");
  /* ******************************************************************************************************************** */
  /* DE VOLGENDE REGELS ZIJN SPECIFIEK VOOR DEZE KLOK                                                                     */
  /* ******************************************************************************************************************** */
  Serial.println("De grote broer van de Tetris klok van Leon (klok 24), waarmee je ook Tetris kunt spelen. Software versie 1.5");
  Serial.print("Deze Tetris klok heeft ");
  Serial.print(NUMLEDS);
  Serial.println(" leds.");
  delay(2000);

  Serial.print("RX2-PIN     : ");
  Serial.println(RX2_PIN);
  Serial.print("TX2-PIN     : ");
  Serial.println(TX2_PIN);
  Serial.print("LED-PIN     : ");
  Serial.println(LED_PIN);
  Serial.print("ROTARY-KEY  : ");
  Serial.println(ROTARY_KEY);
  Serial.print("ROTARY-S1   : ");
  Serial.println(ROTARY_S1);
  Serial.print("ROTARY-S2   : ");
  Serial.println(ROTARY_S2);
  Serial.print("SDA-PIN     : ");
  Serial.println(21);
  Serial.print("SCL-PIN     : ");
  Serial.println(22);
  Serial.print("SW-1-PIN    : ");
  Serial.println(SWITCH_1_PIN);
  Serial.print("SW-2-PIN    : ");
  Serial.println(SWITCH_2_PIN);
  Serial.print("P-UP-PIN    : ");
  Serial.println(PUSHB_UP_PIN);
  Serial.print("P-DOWN-PIN  : ");
  Serial.println(PUSHB_DOWN_PIN);
  Serial.print("P-LEFT-PIN  : ");
  Serial.println(PUSHB_LEFT_PIN);
  Serial.print("P-RIGHT-PIN : ");
  Serial.println(PUSHB_RIGHT_PIN);

  pinMode(ROTARY_KEY, INPUT_PULLDOWN);
  pinMode(ROTARY_S1, INPUT_PULLDOWN);
  pinMode(ROTARY_S2, INPUT_PULLDOWN);
  pinMode(SWITCH_1_PIN, INPUT_PULLUP);
  pinMode(SWITCH_2_PIN, INPUT_PULLUP);
  pinMode(PUSHB_UP_PIN, INPUT_PULLUP);
  pinMode(PUSHB_DOWN_PIN, INPUT_PULLUP);
  pinMode(PUSHB_LEFT_PIN, INPUT_PULLUP);
  pinMode(PUSHB_RIGHT_PIN, INPUT_PULLUP);

  /* Init stored data op de EEPROM, en de highscore en de kleurenmodus ophalen. */
  /* Indien die er nog niet zijn, dan vullen met intiële waarde. Voor de highscore is dat 0. */
  storeddata.begin("gameData", false);
  highScore = storeddata.getInt("highScore", 0);
  KleurenModus = storeddata.getInt("KleurenModus", KM_BLOKJESWAARDE);
  TOONDUBBELEPUNT = storeddata.getBool("TOONDUBBELEPUNT", true);

  /* Initiele vullingen van diverse arrays */
  delay(2000);
  vulBasisGetallen(VAKJE_AAN);
  vulOplossingArray();

  /* Tweede serieel kanaal, deze is om de GPS module te kunnen uitlezen */
  Serial.println("Tweede seriële poort starten");
  Serial1.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);

  /* random initialisator */
  randomSeed(analogRead(0));

  /* NeoPixel matrix starten */
  matrix.begin();

  /* Voor de RTC: real time clock starten */
  Serial.print("RTC-module starten.... ");
  if (!rtc.begin()) {
    Serial.println("Real Time Clock module niet aanwezig. PANIEK. PANIEK.");
    delay(5000);
    Serial.flush();
    abort();
  }
  Serial.println("GELUKT.");

  /* Lees de schakelaars één keer */
  LEON_GOGO = true;
  rKey = digitalRead(ROTARY_KEY);
  rS1 = digitalRead(ROTARY_S1);
  rS2 = digitalRead(ROTARY_S2);
  bool flut = doeIetsMetSchakelaars();

  /* Beginriedeltje met tetrisblokjes LEON 
  if (HOOFDMODUS != MM_GAMEMODUS) {
    Serial.println("Rekenwerk voor LEON");
    rekenwerkLEON();
    Serial.println("Tonen van LEON");
    gogoLEON();
  }*/
  LEON_GOGO = false;

  /* Eerste keer tijd ophalen en start de klok */
  Serial.println("Eerste keer tijd ophalen.... ");
  updateTimeOnRTC();
  while (timeYear < 19) {
    updateTimeOnRTC();
  }
  getTimeFromRTC();
  while (timeSeconds > 45) {
    delay(1000);
    getTimeFromRTC();
  }
  h10 = timeHour / 10;
  vorige_h10 = -1;
  h1 = timeHour % 10;
  vorige_h1 = -1;
  m10 = timeMinutes / 10;
  vorige_m10 = -1;
  m1 = timeMinutes % 10;
  vorige_m1 = -1;
  refreshNuNodig = true;
  berekenMinuut(false, 1000);
  Serial.println("EINDE SETUP... Alles OK. Start klok.");
}

void loop() {
  /* Handel de schakelaars enzo af */
  bool flut = doeIetsMetSchakelaars();

  /* En dan afhankelijk van de gebruikersinput via de schakelaars iets doen, */
  /* hetzij in de klokmodus, hetzij in de gamemodus, hetzij in de verticale klokmodus. */
  /* De klokmodus en de verticale klokmodus zijn vrijwel hetzelfde. */
  if (HOOFDMODUS == MM_GAMEMODUS) {
    loopGameModus();
  } else {
    loopKlokModus();
  }
}

void loopKlokModus() {
  /* Tijd ophalen van de RTC */
  // if ( vorigeTimeSeconds != timeSeconds) { Serial.println( timeSeconds ); }
  vorigeTimeSeconds = timeSeconds;
  if (sync_RTC_nodig()) {
    updateTimeOnRTC();
  } else {
    getTimeFromRTC();
    gooiGPSbufferLeeg();
  }
  vorige_h10 = h10;
  h10 = timeHour / 10;
  vorige_h1 = h1;
  h1 = timeHour % 10;
  vorige_m10 = m10;
  m10 = timeMinutes / 10;
  vorige_m1 = m1;
  m1 = timeMinutes % 10;

  /* Kleurinstellingen bijstellen */
  bepaalKleur();

  /* 's Nachts de LEDs minder helder, da's prettig */
  /* Nu met drie niveaus, middenniveau voor 's ochtends vroeg en 's avonds */
  if ((timeHour < Dawn_Begins_Hour) or (timeHour >= Night_Begins_Hour)) {
    Brightness = Bright_Night;
  } else if ((timeHour < Day_Begins_Hour) or (timeHour >= Dusk_Begins_Hour)) {
    Brightness = Bright_DawnDusk;
  } else {
    Brightness = Bright_Day;
  }

  /* Bij een nieuwe minuut of bij een geforceerde refresh moet je de tijd laten zien */
  /* Maar die refresh slaan we over indien de nieuwe minuut al bijna in aankomst is */
  if ((refreshNuNodig) and (timeSeconds > 45)) {
    refreshNuNodig = false;
  }
  if ((m1 != vorige_m1) or (refreshNuNodig)) {
    if (m1 != vorige_m1) {
      Serial.println(" ");
      Serial.print("Een nieuwe minuut, hiep hoi. ");
      Serial.print(timeYear);
      Serial.print("-");
      Serial.print(timeMonth + 1);
      Serial.print("-");
      Serial.print(timeDay);
      Serial.print("  ");
      Serial.print(h10);
      Serial.print(h1);
      Serial.print(":");
      Serial.print(m10);
      Serial.println(m1);
    }
    if (refreshNuNodig) {
      Serial.println("Even een extra refresh van de tijd uitvoeren.");
    }
    /* Toon de tijd, hetzij horizontaal, hetzij verticaal */
    berekenMinuut(false, 2000);
    if (HOOFDMODUS == MM_VERTICALEMODUS) {
      val2TegelijkY(h10, h1, m10, m1);
    } else {
      val4TegelijkX(h10, h1, m10, m1);
    }
    fadeColor = true;
    refreshNuNodig = false;
    fadeOutStep = 0;
    fadeLaag = LAAG_ONDER;
    secKnip = timeSeconds;
    fadeStart = millis() + 3000;
  }

  if ((HOOFDMODUS == MM_KLOKMODUS) and (TOONDUBBELEPUNT)) {
    /* Bepalen van de dubbele punt kleur  */
    behandelDubbelePunt();
  }

  /* Verwissel de getallen met tetrisblokjes in verschillende kleuren door monochroom gekleurde getallen */
  /* Afhankelijk van de geselecteerde kleurenmodus, uiteraard */
  colorFade();

  /* Even wachten, en dan opnieuw */
  delay(10);
}

void berekenMinuut(bool volgendeMinuut, int timeOut) {
  unsigned long startMillis, gereedMillis, rekenTijd;
  int bereken_m1 = m1;
  int bereken_m10 = m10;
  int bereken_h1 = h1;
  int bereken_h10 = h10;
  startMillis = millis();
  /* Indien is gevraagd om de VOLGENDE minuut te berekenen, dan 1 erbij optellen. */
  /* Plus nog wat gedoe als daardoor de andere getallen ook veranderen */
  if (volgendeMinuut) {
    bereken_m1 = m1 + 1;
    if (bereken_m1 > 9) {
      bereken_m1 = 0;
      bereken_m10++;
    }
    if (bereken_m10 > 5) {
      bereken_m10 = 0;
      bereken_h1++;
    }
    if (bereken_h1 > 9) {
      bereken_h1 = 0;
      bereken_h10++;
    }
    if ((bereken_h10 == 2) and (bereken_h1 == 4)) {
      bereken_h10 = 0;
      bereken_h1 = 0;
    }
  }
  /* En dan het echte rekenwerk */
  Serial.print("Bereken deze minuut ");
  Serial.print(bereken_m10);
  Serial.println(bereken_m1);
  for (int positie = 0; positie < 4; positie++) {
    int oplosGetal;
    if (positie == 0) {
      oplosGetal = bereken_h10;
    }
    if (positie == 1) {
      oplosGetal = bereken_h1;
    }
    if (positie == 2) {
      oplosGetal = bereken_m10;
    }
    if (positie == 3) {
      oplosGetal = bereken_m1;
    }
    solverVulGetal(oplosGetal);
    timeOutMillis = millis() + timeOut;
    int regelsTotdusver = -1;
    const int startBlanco = 0;
    boolean opgelost = solverZoekNieuweStap(positie, oplosGetal, startBlanco, regelsTotdusver);
    if (opgelost) {
      if (millis() > timeOutMillis) {
        Serial.print("TimeOut bij het oplossen van het getal ");
        Serial.println(oplosGetal);
      } else {
        POSITIE_OPGELOST[positie] = true;
      }
    } else {
      Serial.print("Geen oplossing bij het oplossen van het getal ");
      Serial.println(oplosGetal);
      int xpos = 8 * positie;
      if (positie >= 2) {
        xpos = xpos + 2;
      }
      setPixelXY(xpos, CIJFERHOOGTE + 1, Brightness, 0, 0);
    }
  }
  gereedMillis = millis();
  rekenTijd = gereedMillis - startMillis;
  Serial.print("Einde berekening. Rekentijd=");
  Serial.print(rekenTijd);
  Serial.println("ms");
}

/* ********************************************************************************** */
/* Schakelaars en dergelijke meuk                                                     */
/* ********************************************************************************** */
boolean doeIetsMetSchakelaars() {
  boolean ietsGedaan = false;

  /* Eerst de dingen voor de rotary schakelaar uitlezen, te beginnen met het drukknopje */
  vKey = rKey;
  vS1 = rS1;
  vS2 = rS2;
  rKey = digitalRead(ROTARY_KEY);
  rS1 = digitalRead(ROTARY_S1);
  if (rKey == 0) {
    Serial.print("Rotary key gedetecteerd ...");
    delay(25);
    if (rKey == 0) {
      Serial.println("INDERDAAD");
      if (HOOFDMODUS == MM_KLOKMODUS) {
        if (TOONDUBBELEPUNT) {
          TOONDUBBELEPUNT = false;
        } else {
          TOONDUBBELEPUNT = true;
        }
        storeddata.putBool("TOONDUBBELEPUNT", TOONDUBBELEPUNT);
        delay(500);
      }
      if (HOOFDMODUS == MM_GAMEMODUS) {
        eerstekeer = true;
      }
    } else
      Serial.println(" vals alarm");
  }
  /* Daarna de links/rechts draaiknop van de rotary schakelaar */
  if ((rS1 != vS1) and (rS1 == 0)) {
    rS2 = digitalRead(ROTARY_S2);
    delay(10);
    /* Antidender, even testen of het een echte puls is, dus na de delay nog steeds 0 */
    if (digitalRead(ROTARY_S1) == 0) {
      Serial.println("DRAAI ROTARY");
      /* Nu kijken of het linksom of rechtsom was */
      if (rS2 == 0) {
        KleurenModus++;
        if (KleurenModus > MAX_KLEUREN_MODI) {
          KleurenModus = 1;
        }
      } else {
        KleurenModus--;
        if (KleurenModus < 1) {
          KleurenModus = MAX_KLEUREN_MODI;
        }
      }
      nieuweKleurenModus();
      /* En bewaar deze keuze op de EEPROM*/
      storeddata.putInt("KleurenModus", KleurenModus);
      ietsGedaan = true;
    }
  }

  /* Vervolgens de knoppen voor up, down, left en right */
  if ((HOOFDMODUS == MM_GAMEMODUS) and (millis()) > nextInputPossible) {
    if (digitalRead(PUSHB_UP_PIN) == LOW) {
      delay(15);
      if (digitalRead(PUSHB_UP_PIN) == LOW) {
        gameInput = GAME_INPUT_TURN;
      }
    }
    if (digitalRead(PUSHB_LEFT_PIN) == LOW) {
      delay(15);
      if (digitalRead(PUSHB_LEFT_PIN) == LOW) {
        gameInput = GAME_INPUT_LEFT;
      }
    }
    if (digitalRead(PUSHB_RIGHT_PIN) == LOW) {
      delay(15);
      if (digitalRead(PUSHB_RIGHT_PIN) == LOW) {
        gameInput = GAME_INPUT_RIGHT;
      }
    }
    if (digitalRead(PUSHB_DOWN_PIN) == LOW) {
      delay(15);
      if (digitalRead(PUSHB_DOWN_PIN) == LOW) {
        gameInput = GAME_INPUT_DROP;
      }
    }
  }

  /* Tenslotte de flipflop 3 standen schakelaar */
  VORIGE_MODUS = HOOFDMODUS;
  if (digitalRead(SWITCH_1_PIN) == LOW) {
    HOOFDMODUS = MM_KLOKMODUS;
  } else if (digitalRead(SWITCH_2_PIN) == LOW) {
    HOOFDMODUS = MM_GAMEMODUS;
  } else {
    HOOFDMODUS = MM_VERTICALEMODUS;
  }
  if (HOOFDMODUS != VORIGE_MODUS) {
    Serial.print(HOOFDMODUS);
    Serial.print(VORIGE_MODUS);
    Serial.println(" Modeverschil gedetecteerd");
    if ((!eerstekeer) and (!LEON_GOGO)) {
      clearMatrix();
      initDisplay(WK_GEEL);
    }
    eerstekeer = true;
    POSITIE_OPGELOST[0] = false;
    POSITIE_OPGELOST[1] = false;
    POSITIE_OPGELOST[2] = false;
    POSITIE_OPGELOST[3] = false;
    ietsGedaan = true;
    refreshNuNodig = true;
  }
  /* En exit */
  return ietsGedaan;
}

/* ********************************************************************************** */
/* Algemene hulpprocedures                                                            */
/* ********************************************************************************** */

void serialPrintGetal(int getal) {
  switch (getal) {
    case 10:
      Serial.print("L");
      break;
    case 11:
      Serial.print("E");
      break;
    case 12:
      Serial.print("N");
      break;
    default:
      Serial.print(getal);
      break;
  }
}

void printOplossingArray() {
  for (int gg = 0; gg < AANTALCIJFERS; gg++) {
    Serial.print("= ");
    serialPrintGetal(gg);
    Serial.print(" =");
    for (int opl = 0; opl < 5; opl++) {
      Serial.print("  ");
      for (int ss = 0; ss < AANTALSTAPPEN; ss++) {
        if (OPL[gg][opl][ss].blokje == -1) {
          Serial.print("-");
        } else {
          Serial.print(OPL[gg][opl][ss].blokje);
        }
      }
    }
    Serial.println(" ");
  }
}

void printGevonden() {
  Serial.print("Oplossingen gevonden: ");
  for (int opl = 0; opl < 4; opl++) {
    Serial.print(POSITIE_OPGELOST[opl]);
  }
  Serial.println();
}

void bepaal_xPos_yPos(int positie, int xx, int yy, int &xPos, int &yPos) {
  if (HOOFDMODUS == MM_VERTICALEMODUS) {
    int offsetX = (31 - positie * 8) % 16;
    int offsetY = 12;
    if (positie >= 2) {
      offsetX = offsetX - 2;
      offsetY = 0;
    }
    xPos = offsetY + yy;
    yPos = offsetX - xx;
  } else {
    int offsetX = positie * 8;
    if (positie >= 2) {
      offsetX = offsetX + 2;
    }
    xPos = offsetX + xx;
    yPos = yy;
  }
}

int welkeOplossing(int positie) {
  /* Als er netjes een oplossing is gevonden, voor getal G op positie P, geef dan het nummer van die oplossing terug */
  /* Als die oplossing niet is gevonden, val dan terug op de standaardoplossing 0 */
  /* Het resultaat is 0 bij de standaardoplossing, en anders 1, 2, 3 of 4 voor de vier verschillende posities */
  int oplossing;
  if (POSITIE_OPGELOST[positie] == true) {
    oplossing = positie + 1;
  } else {
    oplossing = 0;
  }
  return oplossing;
}

/* ********************************************************************************** */
/* Functies die iets met het display doen                                             */
/* ********************************************************************************** */

void bepaalKleur() {
  if (KleurWissel == WISSELUUR) {
    cijferKleur = 1 + timeHour % 8;
  }
  if (KleurWissel == WISSELDAG) {
    cijferKleur = 1 + timeWeekday;
  }
  if (KleurWissel == WISSELMAAND) {
    cijferKleur = 1 + timeMonth % 8;
  }
  if (KleurWissel == WISSELNIET) {
    cijferKleur = WK_MAGENTA;
  }
  switch (cijferKleur) {
    case WK_ROOD:
      DubbelePuntKleur = WK_WIT;
      break;
    case WK_GROEN:
      DubbelePuntKleur = WK_ROOD;
      break;
    case WK_ORANJE:
      DubbelePuntKleur = WK_GROEN;
      break;
    case WK_MAGENTA:
      DubbelePuntKleur = WK_CYAAN;
      break;
    case WK_CYAAN:
      DubbelePuntKleur = WK_GEEL;
      break;
    case WK_GEEL:
      DubbelePuntKleur = WK_ROOD;
      break;
    case WK_BLAUW:
      DubbelePuntKleur = WK_CYAAN;
      break;
    case WK_WIT:
      DubbelePuntKleur = WK_GROEN;
      break;
  }
  if ((KleurenModus == KM_BLOKJESWAARDE) or (KleurenModus == KM_RND_BLOKKLEUR) or (KleurenModus == KM_VOLGORDELIJK) or (KleurenModus == KM_BLOK_WISSEL)) {
    DubbelePuntKleur = WK_WIT;
  }
}

void convertKleurToRGB(int kleur, int &kr, int &kg, int &kb) {
  /* Bepalen van de RGB-waarden van de kleur, gecalibreerd zodat ze er goed uitzien  */
  switch (kleur) {
    case WK_WIT:
      kr = (float)Brightness * 0.8;
      kg = (float)Brightness * 0.8;
      kb = (float)Brightness * 0.8;
      break;
    case WK_ROOD:
      kr = (float)Brightness * 1.25;
      kg = 0;
      kb = 0;
      break;
    case WK_GROEN:
      kr = 0;
      kg = Brightness;
      kb = 0;
      break;
    case WK_BLAUW:
      kr = 0;
      kg = (float)Brightness / 2;
      kb = (float)Brightness * 1.75;
      break;
    case WK_GEEL:
      kr = Brightness;
      kg = (float)Brightness * 0.9;
      kb = (float)Brightness * 0.1;
      break;
    case WK_MAGENTA:
      kr = (float)Brightness * 1.1;
      kg = 0;
      kb = Brightness;
      break;
    case WK_CYAAN:
      kr = 0;
      kg = Brightness;
      kb = Brightness;
      break;
    case WK_ORANJE:
      kr = (float)Brightness * 1.5;
      kg = (float)Brightness / 2;
      kb = 0;
      break;
    case WK_UIT:
      kr = 0;
      kg = 0;
      kb = 0;
      break;
  }
  if (kr > 255) {
    kr = 255;
  }
  if (kg > 255) {
    kg = 255;
  }
  if (kb > 255) {
    kb = 255;
  }
}

void nieuweKleurenModus() {
  Serial.print("Kleurenmode is nu ");
  Serial.println(KleurenModus);
  clearMatrix();
  toonDisplayGetal(0, KleurenModus, WK_WIT);
  matrix.show();
  delay(1000);
  POSITIE_OPGELOST[0] = false;
  POSITIE_OPGELOST[1] = false;
  POSITIE_OPGELOST[2] = false;
  POSITIE_OPGELOST[3] = false;
  clearMatrix();
  if ((KleurenModus == KM_BLOKJESWAARDE) or (KleurenModus == KM_RND_BLOKKLEUR) or (KleurenModus == KM_VOLGORDELIJK) or (KleurenModus == KM_BLOK_WISSEL)) {
    if (HOOFDMODUS == MM_VERTICALEMODUS) {
      val2TegelijkY(h10, h1, m10, m1);
    } else {
      val4TegelijkX(h10, h1, m10, m1);
    }
    fadeColor = true;
  } else {
    toonDisplayGetal(0, h10, cijferKleur);
    toonDisplayGetal(1, h1, cijferKleur);
    toonDisplayGetal(2, m10, cijferKleur);
    toonDisplayGetal(3, m1, cijferKleur);
    matrix.show();
  }
  POSITIE_OPGELOST[0] = false;
  POSITIE_OPGELOST[1] = false;
  POSITIE_OPGELOST[2] = false;
  POSITIE_OPGELOST[3] = false;
}

void setPixelXY(int x, int y, int red, int green, int blue)
/* Geef een LED een kleur, op basis van X en Y */
{
  matrix.drawPixel(x, y, matrix.Color(red, green, blue));
}

void setPixelHB(int hoogte, int breedte, int red, int green, int blue)
/* Geef vier LEDs een kleur, op basis van hoogte en breedte */
{
  if (hoogte < MAXHOOGTE) {
    matrix.drawPixel(5 + MAXHOOGTE - hoogte, breedte + 1, matrix.Color(red, green, blue));
  }
}

void gameToonScore(boolean welkeScore, int waarde) {
  int g1000, g100, g10, g1, rest;
  g1000 = waarde / 1000;
  rest = waarde - g1000 * 1000;
  g100 = rest / 100;
  rest = rest - g100 * 100;
  g10 = rest / 10;
  g1 = rest - g10 * 10;

  if (g1000 > 0) {
    gameToonScoreCijfer(welkeScore, 0, g1000);
  } else {
    gameToonBlancoCijfer(welkeScore, 0);
  }
  if ((g1000 > 0) or (g100 > 0)) {
    gameToonScoreCijfer(welkeScore, 1, g100);
  } else {
    gameToonBlancoCijfer(welkeScore, 1);
  }
  if ((g1000 > 0) or (g100 > 0) or (g10 > 0)) {
    gameToonScoreCijfer(welkeScore, 2, g10);
  } else {
    gameToonBlancoCijfer(welkeScore, 2);
  }
  gameToonScoreCijfer(welkeScore, 3, g1);
}

void gameToonScoreCijfer(bool welkeScore, int offset, int scorecijfer) {
  int startY = 0;
  if (welkeScore == metHigh) {
    startY = 6;
  }
  /* let op dat de X en Y hier andersom zitten */
  for (int gx = 0; gx < 3; gx++) {
    for (int gy = 0; gy < 5; gy++) {
      if (SCORECIJFERS[scorecijfer][gy][gx] == true) {
        setPixelXY(gy + startY, 1 + gx + 4 * offset, 0, Brightness / 2, Brightness / 2);
      } else {
        setPixelXY(gy + startY, 1 + gx + 4 * offset, 0, 0, 0);
      }
    }
  }
}

void gameToonBlancoCijfer(bool welkeScore, int offset) {
  int startY = 0;
  if (welkeScore == metHigh) {
    startY = 6;
  }
  /* let op dat de X en Y hier andersom zitten */
  for (int gx = 0; gx < 3; gx++) {
    for (int gy = startY; gy < startY + 5; gy++) {
      setPixelXY(gy, 1 + gx + 4 * offset, 0, 0, 0);
    }
  }
}

void gameOver() {
  int rr = Brightness;
  /* G */
  setPixelHB(15, -1, rr, 0, 0);
  setPixelHB(15, 0, rr, 0, 0);
  setPixelHB(15, 1, rr, 0, 0);
  setPixelHB(14, -1, rr, 0, 0);
  setPixelHB(13, -1, rr, 0, 0);
  setPixelHB(13, 1, rr, 0, 0);
  setPixelHB(12, -1, rr, 0, 0);
  setPixelHB(12, 1, rr, 0, 0);
  setPixelHB(11, -1, rr, 0, 0);
  setPixelHB(11, 0, rr, 0, 0);
  setPixelHB(11, 1, rr, 0, 0);
  /* A */
  setPixelHB(15, 3, rr, 0, 0);
  setPixelHB(15, 4, rr, 0, 0);
  setPixelHB(15, 5, rr, 0, 0);
  setPixelHB(14, 5, rr, 0, 0);
  setPixelHB(13, 3, rr, 0, 0);
  setPixelHB(13, 4, rr, 0, 0);
  setPixelHB(13, 5, rr, 0, 0);
  setPixelHB(12, 3, rr, 0, 0);
  setPixelHB(12, 5, rr, 0, 0);
  setPixelHB(11, 3, rr, 0, 0);
  setPixelHB(11, 4, rr, 0, 0);
  setPixelHB(11, 5, rr, 0, 0);
  /* M */
  setPixelHB(15, 7, rr, 0, 0);
  setPixelHB(15, 9, rr, 0, 0);
  setPixelHB(15, 10, rr, 0, 0);
  setPixelHB(14, 7, rr, 0, 0);
  setPixelHB(14, 8, rr, 0, 0);
  setPixelHB(14, 10, rr, 0, 0);
  setPixelHB(13, 7, rr, 0, 0);
  setPixelHB(13, 10, rr, 0, 0);
  setPixelHB(12, 7, rr, 0, 0);
  setPixelHB(12, 10, rr, 0, 0);
  setPixelHB(11, 7, rr, 0, 0);
  setPixelHB(11, 10, rr, 0, 0);
  /* E */
  setPixelHB(15, 12, rr, 0, 0);
  setPixelHB(15, 13, rr, 0, 0);
  setPixelHB(15, 14, rr, 0, 0);
  setPixelHB(14, 12, rr, 0, 0);
  setPixelHB(13, 12, rr, 0, 0);
  setPixelHB(13, 13, rr, 0, 0);
  setPixelHB(12, 12, rr, 0, 0);
  setPixelHB(11, 12, rr, 0, 0);
  setPixelHB(11, 13, rr, 0, 0);
  setPixelHB(11, 14, rr, 0, 0);
  /* O */
  setPixelHB(9, -1, rr, 0, 0);
  setPixelHB(9, 0, rr, 0, 0);
  setPixelHB(9, 1, rr, 0, 0);
  setPixelHB(8, -1, rr, 0, 0);
  setPixelHB(8, 1, rr, 0, 0);
  setPixelHB(7, -1, rr, 0, 0);
  setPixelHB(7, 1, rr, 0, 0);
  setPixelHB(6, -1, rr, 0, 0);
  setPixelHB(6, 1, rr, 0, 0);
  setPixelHB(5, -1, rr, 0, 0);
  setPixelHB(5, 0, rr, 0, 0);
  setPixelHB(5, 1, rr, 0, 0);
  /* V */
  setPixelHB(9, 3, rr, 0, 0);
  setPixelHB(9, 5, rr, 0, 0);
  setPixelHB(8, 3, rr, 0, 0);
  setPixelHB(8, 5, rr, 0, 0);
  setPixelHB(7, 3, rr, 0, 0);
  setPixelHB(7, 5, rr, 0, 0);
  setPixelHB(6, 3, rr, 0, 0);
  setPixelHB(6, 4, rr, 0, 0);
  setPixelHB(6, 5, rr, 0, 0);
  setPixelHB(5, 4, rr, 0, 0);
  /* E */
  setPixelHB(9, 7, rr, 0, 0);
  setPixelHB(9, 8, rr, 0, 0);
  setPixelHB(9, 9, rr, 0, 0);
  setPixelHB(8, 7, rr, 0, 0);
  setPixelHB(7, 7, rr, 0, 0);
  setPixelHB(7, 8, rr, 0, 0);
  setPixelHB(6, 7, rr, 0, 0);
  setPixelHB(5, 7, rr, 0, 0);
  setPixelHB(5, 8, rr, 0, 0);
  setPixelHB(5, 9, rr, 0, 0);
  /* R */
  setPixelHB(9, 11, rr, 0, 0);
  setPixelHB(9, 12, rr, 0, 0);
  setPixelHB(9, 13, rr, 0, 0);
  setPixelHB(9, 14, rr, 0, 0);
  setPixelHB(8, 11, rr, 0, 0);
  setPixelHB(8, 14, rr, 0, 0);
  setPixelHB(7, 11, rr, 0, 0);
  setPixelHB(7, 12, rr, 0, 0);
  setPixelHB(7, 13, rr, 0, 0);
  setPixelHB(7, 14, rr, 0, 0);
  setPixelHB(6, 11, rr, 0, 0);
  setPixelHB(6, 13, rr, 0, 0);
  setPixelHB(5, 11, rr, 0, 0);
  setPixelHB(5, 14, rr, 0, 0);
}

void clearMatrix()
/* Alle LEDs UIT */
{
  for (int ix = 0; ix < MATRIX_X; ix++) {
    for (int iy = 0; iy < MATRIX_Y; iy++) {
      setPixelXY(ix, iy, 0, 0, 0);
    }
  }
}

void initDisplay(int initKleur) {
  Serial.print("Init display LEON in kleur ");
  Serial.println(initKleur);
  toonDisplayGetal(0, LETTER_L, initKleur);
  toonDisplayGetal(1, LETTER_E, initKleur);
  toonDisplayGetal(2, 0, initKleur);
  toonDisplayGetal(3, LETTER_N, initKleur);
  matrix.show();
}

void rekenwerkLEON() {
  /* Rekenwerk voor LEON */
  int regelsTotdusver;
  boolean opgelost;
  POSITIE_OPGELOST[0] = false;
  solverVulGetal(LETTER_L);
  timeOutMillis = millis() + 500;
  regelsTotdusver = -1;
  opgelost = solverZoekNieuweStap(0, LETTER_L, 0, regelsTotdusver);
  if ((opgelost) and (millis() < timeOutMillis)) {
    POSITIE_OPGELOST[0] = true;
  }
  POSITIE_OPGELOST[1] = false;
  solverVulGetal(LETTER_E);
  timeOutMillis = millis() + 500;
  regelsTotdusver = -1;
  opgelost = solverZoekNieuweStap(1, LETTER_E, 0, regelsTotdusver);
  if ((opgelost) and (millis() < timeOutMillis)) {
    POSITIE_OPGELOST[1] = true;
  }
  POSITIE_OPGELOST[2] = false;
  solverVulGetal(0);
  timeOutMillis = millis() + 500;
  regelsTotdusver = -1;
  opgelost = solverZoekNieuweStap(2, 0, 0, regelsTotdusver);
  if ((opgelost) and (millis() < timeOutMillis)) {
    POSITIE_OPGELOST[2] = true;
  }
  POSITIE_OPGELOST[3] = false;
  solverVulGetal(LETTER_N);
  timeOutMillis = millis() + 2000;
  regelsTotdusver = -1;
  unsigned long timeOut2 = millis() + 2000;
  opgelost = solverZoekNieuweStap(3, LETTER_N, 0, regelsTotdusver);
  bool kutzooi2 = (millis() < timeOut2);
  if ((opgelost) and (millis() < timeOut2)) {
    POSITIE_OPGELOST[3] = true;
  }
}

void gogoLEON() {
  if (HOOFDMODUS == MM_VERTICALEMODUS) {
    val2TegelijkY(LETTER_L, LETTER_E, 0, LETTER_N);
  } else {
    val4TegelijkX(LETTER_L, LETTER_E, 0, LETTER_N);
  }
  delay(5000);
  POSITIE_OPGELOST[0] = false;
  POSITIE_OPGELOST[1] = false;
  POSITIE_OPGELOST[2] = false;
  POSITIE_OPGELOST[3] = false;
}

void toonDisplayGetal(int positie, int waarmee, int kleur) {
  int klr, klg, klb;
  int xPos, yPos;
  for (int cy = 0; cy < CIJFERHOOGTE; cy++) {
    for (int cx = 0; cx < CIJFERBREEDTE; cx++) {
      convertKleurToRGB(kleur, klr, klg, klb);
      bepaal_xPos_yPos(positie, cx, cy, xPos, yPos);
      if (GETAL[waarmee][cx][cy] == VAKJE_AAN) {
        setPixelXY(xPos, yPos, klr, klg, klb);
      } else {
        setPixelXY(xPos, yPos, 0, 0, 0);
      }
    }
  }
}

void toonDisplayInBlokKleur(int w1, int w2, int w3, int w4, int kBasis)
/* Veiligheidje om te zorgen dat het display altijd goed getoond wordt na het vallen van de getallen, */
/* ook als er lege vakjes zijn overgebleven doordat er te weinig tijd was voor draaien en schuiven */
/* MAAR HELAAS, DIE TRUC WERKT NIET MET ALLE KLEURENMODI */
{
  int klr, klg, klb, xPos, yPos;
  const int x = 0;
  const int y = 1;
  int valGetal[4] = { w1, w2, w3, w4 };
  Serial.println(" ");
  Serial.println("Toon Display in blokkleur");
  /* Eerst alles leegmaken */
  clearMatrix();
  /* Daarna getallen opnieuw plaatsen */
  for (int stap = 0; stap < AANTALSTAPPEN; stap++) {
    for (int positie = 0; positie < 4; positie++) {
      int tb = OPL[valGetal[positie]][welkeOplossing(positie)][stap].blokje;
      if (tb > -1) {
        int td = OPL[valGetal[positie]][welkeOplossing(positie)][stap].draai;
        int tx = OPL[valGetal[positie]][welkeOplossing(positie)][stap].xcoord;
        int ty = OPL[valGetal[positie]][welkeOplossing(positie)][stap].ycoord;
        int tb = OPL[valGetal[positie]][welkeOplossing(positie)][stap].blokje;
        int volgordeKleur = 1 + ((kBasis + stap + tb) % (AANTALBLOKJES - 1));
        int wisselKleur = 1 + ((kBasis + tb) % (AANTALBLOKJES - 1));
        int guidelineColor = guidelineColorMap[tb];
        switch (KleurenModus) {
          case KM_BLOKJESWAARDE:
            convertKleurToRGB(guidelineColor, klr, klg, klb);
            break;
          case KM_BLOK_DAN_MONO: 
            convertKleurToRGB(guidelineColor, klr, klg, klb);
            break;
          case KM_VOLGORDELIJK:
            convertKleurToRGB(volgordeKleur, klr, klg, klb);
            break;
          case KM_VOLG_DAN_MONO:
            convertKleurToRGB(volgordeKleur, klr, klg, klb);
            break;
          case KM_BLOK_WISSEL:
            convertKleurToRGB(wisselKleur, klr, klg, klb);
            break;
          case KM_BLW_DAN_MONO:
            convertKleurToRGB(wisselKleur, klr, klg, klb);
            break;
          case KM_METEEN_MONO:
            convertKleurToRGB(cijferKleur, klr, klg, klb);
            break;
          default:
            klr = 0;
            klg = 0;
            klb = 0;
            break;
        }
        for (int vakje = 0; vakje < 4; vakje++) {
          int tvx = tetrisBlokje[tb][td][vakje][x];
          int tvy = tetrisBlokje[tb][td][vakje][y];
          bepaal_xPos_yPos(positie, tx + tvx, ty + tvy, xPos, yPos);
          setPixelXY(xPos, yPos, klr, klg, klb);
        }
      }
    }
  }
  matrix.show();
}

void toonDisplayGetalRegel(int positie, int waarmee, int regelnr, int kleur) {
  for (int cx = 0; cx < CIJFERBREEDTE; cx++) {
    int klr, klg, klb;
    int xPos, yPos;
    convertKleurToRGB(kleur, klr, klg, klb);
    for (int ix = 0; ix < CIJFERBREEDTE; ix++) {
      bepaal_xPos_yPos(positie, ix, regelnr, xPos, yPos);
      if (GETAL[waarmee][ix][regelnr] == VAKJE_AAN) {
        setPixelXY(xPos, yPos, klr, klg, klb);
      } else {
        setPixelXY(xPos, yPos, 0, 0, 0);
      }
    }
  }
}

void behandelDubbelePunt() {
  /* Bepalen van de dubbele punt kleur  */
  int dpr, dpg, dpb;
  convertKleurToRGB(DubbelePuntKleur, dpr, dpg, dpb);
  /* op de even seconde, knipper dubbele punt aan */
  if ((timeSeconds != secKnip) and (timeSeconds % 2 == 0) and (TOONDUBBELEPUNT)) {
    secKnip = timeSeconds;
    setPixelXY(15, 2, dpr, dpg, dpb);
    setPixelXY(15, 3, dpr, dpg, dpb);
    setPixelXY(16, 2, dpr, dpg, dpb);
    setPixelXY(16, 3, dpr, dpg, dpb);
    setPixelXY(15, 6, dpr, dpg, dpb);
    setPixelXY(15, 7, dpr, dpg, dpb);
    setPixelXY(16, 6, dpr, dpg, dpb);
    setPixelXY(16, 7, dpr, dpg, dpb);
    matrix.show();
  }
  /* op de oneven seconde, knipper dubbele punt uit */
  if ((timeSeconds != secKnip) and (timeSeconds % 2 == 1)) {
    secKnip = timeSeconds;
    setPixelXY(15, 2, 0, 0, 0);
    setPixelXY(15, 3, 0, 0, 0);
    setPixelXY(16, 2, 0, 0, 0);
    setPixelXY(16, 3, 0, 0, 0);
    setPixelXY(15, 6, 0, 0, 0);
    setPixelXY(15, 7, 0, 0, 0);
    setPixelXY(16, 6, 0, 0, 0);
    setPixelXY(16, 7, 0, 0, 0);
    matrix.show();
  }
}
void colorFade()
/* Verwissel de getallen met tetrisblokjes in verschillende kleuren door monochroom gekleurde getallen */
/* Afhankelijk van de geselecteerde kleurenmodus, uiteraard */
{
  if (HOOFDMODUS == MM_KLOKMODUS) {
    /* Fade in horizontale modus is best wel simpel */
    if (((KleurenModus == KM_BLOK_DAN_MONO) or (KleurenModus == KM_RND_DAN_MONO) or (KleurenModus == KM_VOLG_DAN_MONO) or (KleurenModus == KM_BLW_DAN_MONO)) and ((millis() > fadeStart) and (fadeOutStep < CIJFERHOOGTE))) {
      if (fadeColor) {
        toonDisplayGetalRegel(0, h10, fadeOutStep, cijferKleur);
        toonDisplayGetalRegel(1, h1, fadeOutStep, cijferKleur);
        toonDisplayGetalRegel(2, m10, fadeOutStep, cijferKleur);
        toonDisplayGetalRegel(3, m1, fadeOutStep, cijferKleur);
        matrix.show();
        fadeOutStep++;
        fadeStart = millis() + 250;
      }
    }
    if (fadeOutStep >= CIJFERHOOGTE) {
      fadeColor = false;
    }
  } else {
    /* En dit moet-ie doen indien verticale modus, dus iets ingewikkelder */
    if (((KleurenModus == KM_BLOK_DAN_MONO) or (KleurenModus == KM_RND_DAN_MONO) or (KleurenModus == KM_VOLG_DAN_MONO) or (KleurenModus == KM_BLW_DAN_MONO)) and ((millis() > fadeStart) and (fadeOutStep < CIJFERHOOGTE))) {
      if (fadeColor) {
        if (fadeLaag == LAAG_ONDER) {
          toonDisplayGetalRegel(2, m10, fadeOutStep, cijferKleur);
          toonDisplayGetalRegel(3, m1, fadeOutStep, cijferKleur);
        } else if (fadeOutStep >= 0) {
          toonDisplayGetalRegel(0, h10, fadeOutStep, cijferKleur);
          toonDisplayGetalRegel(1, h1, fadeOutStep, cijferKleur);
        }
        matrix.show();
        fadeOutStep++;
        fadeStart = millis() + 250;
      }
    }
    if (fadeOutStep >= CIJFERHOOGTE) {
      if (fadeLaag == LAAG_ONDER) {
        fadeOutStep = -2;
        fadeLaag = LAAG_BOVEN;
      } else {
        fadeColor = false;
        fadeLaag = LAAG_ONDER;
      }
    }
  }
}

void val4TegelijkX(int w1, int w2, int w3, int w4)
/* Deze procedure, en zijn verticale 2Y-broertje, laten de blokjes voor de getallen van de nieuwe minuut vallen. */
/* De complexiteit zit 'm erin, dat: */
/* - sommige blokjes onderweg naar beneden nog moeten draaien */
/* - de blokjes in een andere kolom starten dan waarin ze uiteindelijk terecht moeten komen */
/* - de blokjes niet tegelijk mogen starten met vallen */
/* Die drie dingen worden respectievelijke gedaan door: */
/* - tvd=valDraai (startwaarde) versus td=draai  (uiteindelijke waarde) */
/* - txNu=valXnu  (startwaarde) versus tx=xcoord (uiteindelijke waarde) */
/* - eiPlusMin[p] en rmax */
{
  int klr, klg, klb, xPos, yPos;
  const int x = 0;
  const int y = 1;
  const int rr = 8;
  int appeltje, eitje, eiminimum;
  int eiPlusMin[4] = { random(rr), random(rr), random(rr), random(rr) };
  int valGetal[4] = { w1, w2, w3, w4 };
  boolean GEDRAAID;
  boolean GEVALLEN_EI;

  CIJFERS_VALLEN = true;
  int kBasis = random(100) % (AANTALBLOKJES - 1);
  Serial.print("Start Val 4X, timeSeconds=");
  Serial.println(timeSeconds);
  // printGevonden();
  // printOplossingArray();
  /* Eerst alles leegmaken */
  clearMatrix();
  /* Stiekem een paar blokjes vooaraf draaien */
  vDraaiEnSchuif16(w1, w2, w3, w4);
  /* Daarna getallen, met 4 tegelijk, opnieuw laten vallen */
  for (int stap = 0; stap < AANTALSTAPPEN; stap++) {
    int rBasis = random(100) % (AANTALBLOKJES - 1);
    int rmax = 0;
    for (int p = 0; p < 4; p++) {
      eiPlusMin[p] = random(rr);
      if (eiPlusMin[p] > rmax) {
        rmax = eiPlusMin[p];
      }
    }
    eitje = rmax + MATRIX_Y - 1;
    eiminimum = rmax + MATRIX_Y - 1;
    do {
      GEVALLEN_EI = false;
      for (int positie = 0; positie < 4; positie++) {
        int tb = OPL[valGetal[positie]][welkeOplossing(positie)][stap].blokje;
        if (tb > -1) {
          int td = OPL[valGetal[positie]][welkeOplossing(positie)][stap].draai;
          int tvd = OPL[valGetal[positie]][welkeOplossing(positie)][stap].valDraai;
          int tx = OPL[valGetal[positie]][welkeOplossing(positie)][stap].xcoord;
          int txNu = OPL[valGetal[positie]][welkeOplossing(positie)][stap].valXnu;
          int ty = OPL[valGetal[positie]][welkeOplossing(positie)][stap].ycoord;
          int tb = OPL[valGetal[positie]][welkeOplossing(positie)][stap].blokje;
          int volgordeKleur = 1 + ((kBasis + stap + tb) % (AANTALBLOKJES - 1));
          int randomKleur = 1 + ((rBasis + stap + positie + tb) % (AANTALBLOKJES - 1));
          int wisselKleur = 1 + ((kBasis + tb) % (AANTALBLOKJES - 1));
          if (ty < eiminimum) {
            eiminimum = ty;
          }
          int eiPM = eitje - eiPlusMin[positie];
          if ((eiPM >= ty) and (eiPM < MATRIX_Y)) {
            GEVALLEN_EI = true;
            int guidelineColor = guidelineColorMap[tb];
            switch (KleurenModus) {
              case KM_BLOKJESWAARDE:
                convertKleurToRGB(guidelineColor, klr, klg, klb);
                break;
              case KM_BLOK_DAN_MONO:
                convertKleurToRGB(guidelineColor, klr, klg, klb);
                break;
              case KM_RND_BLOKKLEUR:
                convertKleurToRGB(randomKleur, klr, klg, klb);
                break;
              case KM_RND_DAN_MONO:
                convertKleurToRGB(randomKleur, klr, klg, klb);
                break;
              case KM_VOLGORDELIJK:
                convertKleurToRGB(volgordeKleur, klr, klg, klb);
                break;
              case KM_VOLG_DAN_MONO:
                convertKleurToRGB(volgordeKleur, klr, klg, klb);
                break;
              case KM_BLOK_WISSEL:
                convertKleurToRGB(wisselKleur, klr, klg, klb);
                break;
              case KM_BLW_DAN_MONO:
                convertKleurToRGB(wisselKleur, klr, klg, klb);
                break;
              case KM_METEEN_MONO:
                convertKleurToRGB(cijferKleur, klr, klg, klb);
                break;
            }
            for (int vakje = 0; vakje < 4; vakje++) {
              int tvx = tetrisBlokje[tb][tvd][vakje][x];
              int tvy = tetrisBlokje[tb][tvd][vakje][y];
              bepaal_xPos_yPos(positie, txNu + tvx, eiPM + tvy + 1, xPos, yPos);
              setPixelXY(xPos, yPos, 0, 0, 0);
              setPixelXY(xPos, yPos + 1, 0, 0, 0);
              if (yPos >= CIJFERHOOGTE) {
                setPixelXY(xPos - 2, yPos, 0, 0, 0);
                setPixelXY(xPos - 1, yPos, 0, 0, 0);
                setPixelXY(xPos + 1, yPos, 0, 0, 0);
                setPixelXY(xPos + 2, yPos, 0, 0, 0);
              }
              if (yPos + 1 >= CIJFERHOOGTE) {
                setPixelXY(xPos - 3, yPos + 1, 0, 0, 0);
                setPixelXY(xPos - 2, yPos + 1, 0, 0, 0);
                setPixelXY(xPos - 1, yPos + 1, 0, 0, 0);
                setPixelXY(xPos + 1, yPos + 1, 0, 0, 0);
                setPixelXY(xPos + 2, yPos + 1, 0, 0, 0);
                setPixelXY(xPos + 3, yPos + 1, 0, 0, 0);
              }
              if (yPos + 2 >= CIJFERHOOGTE) {
                setPixelXY(xPos - 1, yPos + 2, 0, 0, 0);
                setPixelXY(xPos, yPos + 2, 0, 0, 0);
                setPixelXY(xPos + 1, yPos + 2, 0, 0, 0);
              }
            }
            GEDRAAID = false;
            if (tvd != td) {
              if (random(100) < draaiKans16(valGetal[positie], eiPM, stap)) {
                do {
                  GEDRAAID = true;
                  tvd++;
                  if (tvd > 3) {
                    tvd = 0;
                  }
                } while (tetrisBlokje[tb][tvd][0][0] == NM);
                OPL[valGetal[positie]][welkeOplossing(positie)][stap].valDraai = tvd;
                for (int vvv = 0; vvv < 4; vvv++) {
                  if ((positie == 3) and (txNu + tetrisBlokje[tb][tvd][vvv][x] > 7)) {
                    txNu--;
                  }
                  if ((positie == 0) and (txNu + tetrisBlokje[tb][tvd][vvv][x] < 0)) {
                    txNu++;
                  }
                }
              }
            }
            if ((txNu != tx) and (!GEDRAAID)) {
              if (random(100) < schuifKans16(valGetal[positie], eiPM, stap)) {
                if (tx > txNu) {
                  txNu++;
                }
                for (int vvv = 0; vvv < 4; vvv++) {
                  if ((positie == 3) and (txNu + tetrisBlokje[tb][tvd][vvv][x] > 7)) {
                    txNu--;
                  }
                }
                if (tx < txNu) {
                  txNu--;
                }
                OPL[valGetal[positie]][welkeOplossing(positie)][stap].valXnu = txNu;
              }
            }
            for (int vakje = 0; vakje < 4; vakje++) {
              int tvx = tetrisBlokje[tb][tvd][vakje][x];
              int tvy = tetrisBlokje[tb][tvd][vakje][y];
              bepaal_xPos_yPos(positie, txNu + tvx, eiPM + tvy, xPos, yPos);
              setPixelXY(xPos, yPos, klr, klg, klb);
            }
          }
        }
      }
      if (GEVALLEN_EI) {
        matrix.show();
        delay(35);
      }
      /* Als er iets met schakelaars gedaan is, ERUIT !!! */
      if (doeIetsMetSchakelaars()) {
        Serial.println("Iets gedaan met schakelaars");
        clearMatrix();
        return;
      }
      eitje--;
    } while (eitje >= eiminimum);
  }
  /* Veiligheidje om te zorgen dat er geen losse pixels of gaatjes overblijven als er te weinig tijd was voor draaien en schuiven */
  /* Helaas werkt die truc niet in alle gevallen */
  if ((!LEON_GOGO) and (KleurenModus != KM_RND_BLOKKLEUR) and (KleurenModus != KM_RND_DAN_MONO) and (KleurenModus != KM_VOLGORDELIJK) and (KleurenModus != KM_VOLG_DAN_MONO)) {
    toonDisplayInBlokKleur(h10, h1, m10, m1, kBasis);
  }
  getTimeFromRTC();
  Serial.print("Einde Val 4X, timeSeconds=");
  Serial.println(timeSeconds);
  /* Gereedmaken voor berekening van de volgende minuut */
  POSITIE_OPGELOST[0] = false;
  POSITIE_OPGELOST[1] = false;
  POSITIE_OPGELOST[2] = false;
  POSITIE_OPGELOST[3] = false;
  CIJFERS_VALLEN = false;
  refreshNuNodig = false;
}

void val2TegelijkY(int w1, int w2, int w3, int w4)
/* Deze procedure, en zijn horizontale 4X-broertje, laten de blokjes voor de getallen van de nieuwe minuut vallen. */
/* De complexiteit zit 'm erin, dat: */
/* - sommige blokjes onderweg naar beneden nog moeten draaien */
/* - de blokjes in een andere kolom starten dan waarin ze uiteindelijk terecht moeten komen */
/* - de blokjes niet tegelijk mogen starten met vallen */
/* Die drie dingen worden respectievelijke gedaan door: */
/* - tvd=valDraai (startwaarde) versus td=draai  (uiteindelijke waarde) */
/* - txNu=valXnu  (startwaarde) versus tx=xcoord (uiteindelijke waarde) */
/* - eiPlusMin[p] en rmax */
{
  const int ONDER = 0;
  const int BOVEN = 1;
  const int x = 0;
  const int y = 1;
  const int rr = 8;
  int klr, klg, klb, xPos, yPos;
  int appeltje, eitje, eiminimum;
  bool draaiNu = false;
  int eiPlusMin[4] = { random(rr), random(rr), random(rr), random(rr) };
  int valGetal[4] = { w1, w2, w3, w4 };
  bool GEDRAAID = false;
  boolean GEVALLEN_EI = false;
  int AANTALDRAAI = 0;
  int laatste_tx, laatste_txNu, laatste_td, laatste_tvd;

  CIJFERS_VALLEN = true;
  int kBasis = random(100) % (AANTALBLOKJES - 1);
  Serial.print("Start Val 2Y, timeSeconds=");
  Serial.println(timeSeconds);
  printGevonden();
  printOplossingArray();
  /* Eerst alles leegmaken */
  clearMatrix();
  /* Stiekem een paar blokjes vooaraf draaien */
  vDraaiEnSchuif32(w1, w2, w3, w4);
  /* Daarna de getallen opnieuw laten vallen, eerst de onderlaag, daarna de bovenlaag */
  for (int laag = ONDER; laag <= BOVEN; laag++) {
    for (int stap = 0; stap < AANTALSTAPPEN; stap++) {
      int rBasis = random(100) % (AANTALBLOKJES - 1);
      int rmax = 0;
      for (int p = 0; p < 4; p++) {
        eiPlusMin[p] = random(rr);
        if (eiPlusMin[p] > rmax) {
          rmax = eiPlusMin[p];
        }
      }
      if (laag == ONDER) {
        appeltje = 2;
        eitje = rmax + MATRIX_X - 1;
      } else {
        appeltje = 0;
        eitje = rmax + MATRIX_Y - 1;
      }
      GEVALLEN_EI = false;
      do {
        if (laag == ONDER) {
          eiminimum = rmax + MATRIX_X - 1;
        } else {
          eiminimum = rmax + MATRIX_Y - 1;
        }
        for (int positie = appeltje; positie < appeltje + 2; positie++) {
          draaiNu = false;
          int tb = OPL[valGetal[positie]][welkeOplossing(positie)][stap].blokje;
          if (tb > -1) {
            int td = OPL[valGetal[positie]][welkeOplossing(positie)][stap].draai;
            int tvd = OPL[valGetal[positie]][welkeOplossing(positie)][stap].valDraai;
            int tx = OPL[valGetal[positie]][welkeOplossing(positie)][stap].xcoord;
            int txNu = OPL[valGetal[positie]][welkeOplossing(positie)][stap].valXnu;
            int ty = OPL[valGetal[positie]][welkeOplossing(positie)][stap].ycoord;
            int volgordeKleur = 1 + ((kBasis + stap + positie) % (AANTALBLOKJES - 1));
            int randomKleur = 1 + ((rBasis + stap + positie + tb) % (AANTALBLOKJES - 1));
            int wisselKleur = 1 + ((kBasis + tb) % (AANTALBLOKJES - 1));
            if (ty < eiminimum) {
              eiminimum = ty;
            }
            int eiPM = eitje - eiPlusMin[positie];
            if ((eiPM >= ty) and (eiPM < MATRIX_X)) {
              GEVALLEN_EI = true;
              switch (KleurenModus) {
                case KM_BLOKJESWAARDE:
                  convertKleurToRGB(tb, klr, klg, klb);
                  break;
                case KM_BLOK_DAN_MONO:
                  convertKleurToRGB(tb, klr, klg, klb);
                  break;
                case KM_RND_BLOKKLEUR:
                  convertKleurToRGB(randomKleur, klr, klg, klb);
                  break;
                case KM_RND_DAN_MONO:
                  convertKleurToRGB(randomKleur, klr, klg, klb);
                  break;
                case KM_VOLGORDELIJK:
                  convertKleurToRGB(volgordeKleur, klr, klg, klb);
                  break;
                case KM_VOLG_DAN_MONO:
                  convertKleurToRGB(volgordeKleur, klr, klg, klb);
                  break;
                case KM_BLOK_WISSEL:
                  convertKleurToRGB(wisselKleur, klr, klg, klb);
                  break;
                case KM_BLW_DAN_MONO:
                  convertKleurToRGB(wisselKleur, klr, klg, klb);
                  break;
                case KM_METEEN_MONO:
                  convertKleurToRGB(cijferKleur, klr, klg, klb);
                  break;
              }
              for (int vakje = 0; vakje < 4; vakje++) {
                int tvx = tetrisBlokje[tb][tvd][vakje][x];
                int tvy = tetrisBlokje[tb][tvd][vakje][y];
                bepaal_xPos_yPos(positie, txNu + tvx, eiPM + tvy + 1, xPos, yPos);
                setPixelXY(xPos, yPos, 0, 0, 0);
                setPixelXY(xPos + 1, yPos, 0, 0, 0);
                if (xPos >= 2 * CIJFERHOOGTE + 2) {
                  setPixelXY(xPos, yPos - 2, 0, 0, 0);
                  setPixelXY(xPos, yPos - 1, 0, 0, 0);
                  setPixelXY(xPos, yPos + 1, 0, 0, 0);
                  setPixelXY(xPos, yPos + 2, 0, 0, 0);
                }
                if (xPos + 1 >= 2 * CIJFERHOOGTE + 2) {
                  setPixelXY(xPos + 1, yPos - 3, 0, 0, 0);
                  setPixelXY(xPos + 1, yPos - 2, 0, 0, 0);
                  setPixelXY(xPos + 1, yPos - 1, 0, 0, 0);
                  setPixelXY(xPos + 1, yPos + 1, 0, 0, 0);
                  setPixelXY(xPos + 1, yPos + 2, 0, 0, 0);
                  setPixelXY(xPos + 1, yPos + 3, 0, 0, 0);
                }
                if (xPos + 2 >= 2 * CIJFERHOOGTE + 2) {
                  setPixelXY(xPos + 2, yPos - 1, 0, 0, 0);
                  setPixelXY(xPos + 2, yPos, 0, 0, 0);
                  setPixelXY(xPos + 2, yPos + 1, 0, 0, 0);
                }
              }
              GEDRAAID = false;
              if (tvd != td) {
                if (random(100) < draaiKans32(valGetal[positie], eiPM, stap)) {
                  //              if ( (( positie>1 ) and ( random (100) < draaiKans32( valGetal[positie], eiPM, stap )))
                  //              or   (( positie<2 ) and ( random (100) < draaiKans16( valGetal[positie], eiPM, stap ))) ) {
                  do {
                    GEDRAAID = true;
                    AANTALDRAAI++;
                    tvd++;
                    if (tvd > 3) {
                      tvd = 0;
                    }
                  } while (tetrisBlokje[tb][tvd][0][0] == NM);
                  OPL[valGetal[positie]][welkeOplossing(positie)][stap].valDraai = tvd;
                  /* Voorkomen dat-ie door de draaiactie over het randje gaat */
                  for (int vvv = 0; vvv < 4; vvv++) {
                    if ((positie == 3) and (txNu + tetrisBlokje[tb][tvd][vvv][x] > 7)) {
                      txNu--;
                    }
                    if ((positie == 0) and (txNu + tetrisBlokje[tb][tvd][vvv][x] < 0)) {
                      txNu++;
                    }
                  }
                }
              }
              if ((txNu != tx) and (!GEDRAAID)) {
                if (random(100) < schuifKans32(eiPM, stap)) {
                  //              if ( (( positie>1 ) and ( random (100) < schuifKans32( eiPM, stap )))
                  //              or   (( positie<2 ) and ( random (100) < schuifKans16( valGetal[positie], eiPM, stap ))) ) {
                  if (tx > txNu) {
                    txNu++;
                  }
                  for (int vvv = 0; vvv < 4; vvv++) {
                    if ((positie == 3) and (txNu + tetrisBlokje[tb][tvd][vvv][x] > 7)) {
                      txNu--;
                    }
                  }
                  if (tx < txNu) {
                    txNu--;
                  }
                  OPL[valGetal[positie]][welkeOplossing(positie)][stap].valXnu = txNu;
                }
              }
              for (int vakje = 0; vakje < 4; vakje++) {
                int tvx = tetrisBlokje[tb][tvd][vakje][x];
                int tvy = tetrisBlokje[tb][tvd][vakje][y];
                bepaal_xPos_yPos(positie, txNu + tvx, eiPM + tvy, xPos, yPos);
                setPixelXY(xPos, yPos, klr, klg, klb);
              }
            }
            laatste_tx = tx;
            laatste_txNu = txNu;
            laatste_td = td;
            laatste_tvd = tvd;
          }
        }

        if (GEVALLEN_EI) {
          matrix.show();
          delay(10);
        }
        /* Als er iets met schakelaars gedaan is, ERUIT !!! */
        if (doeIetsMetSchakelaars()) {
          Serial.println("Iets gedaan met schakelaars");
          clearMatrix();
          return;
        }
        eitje--;
      } while (eitje >= eiminimum);
    }
    if (laatste_td != laatste_tvd) {
      Serial.println("NIET OP TIJD GEDRAAID  !!!!");
    }
    if (laatste_tx != laatste_txNu) {
      Serial.println("NIET OP TIJD GESCHOVEN !!!!");
    }
  }
  /* Veiligheidje om te zorgen dat er geen losse pixels of gaatjes overblijven als er te weinig tijd was voor draaien en schuiven */
  /* Helaas werkt die truc niet in alle gevallen */
  if ((!LEON_GOGO) and (KleurenModus != KM_RND_BLOKKLEUR) and (KleurenModus != KM_RND_DAN_MONO)) {
    toonDisplayInBlokKleur(h10, h1, m10, m1, kBasis);
  }
  getTimeFromRTC();
  Serial.print("Einde Val 2Y, timeSeconds=");
  Serial.print(timeSeconds);
  Serial.print(" Gedraaid:");
  Serial.println(AANTALDRAAI);
  /* Gereedmaken voor berekening van de volgende minuut */
  POSITIE_OPGELOST[0] = false;
  POSITIE_OPGELOST[1] = false;
  POSITIE_OPGELOST[2] = false;
  POSITIE_OPGELOST[3] = false;
  CIJFERS_VALLEN = false;
  refreshNuNodig = false;
}

void vDraaiEnSchuif16(int w1, int w2, int w3, int w4)
/* Procedure die voor de uitgangssituatie zorgt, voor wat betreft blokjes die tijdens hun val nog moeten draaien of schuiven. */
/* Deze is voor de horizontale variant. En uiteraard is er ook een verticaal broertje. */
{
  const int x = 0;
  const int y = 1;
  int appeltje, eitje, eiminimum;
  int valGetal[4] = { w1, w2, w3, w4 };
  for (int pp = 0; pp < 4; pp++) {
    for (int ss = 0; ss < AANTALSTAPPEN; ss++) {
      int blokje = OPL[valGetal[pp]][welkeOplossing(pp)][ss].blokje;
      int draai = OPL[valGetal[pp]][welkeOplossing(pp)][ss].draai;
      int valDraai = OPL[valGetal[pp]][welkeOplossing(pp)][ss].draai;
      OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu = 1 + random(5);
      while (OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu - OPL[valGetal[pp]][welkeOplossing(pp)][ss].xcoord > 2) {
        OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu--;
      };
      while (OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu - OPL[valGetal[pp]][welkeOplossing(pp)][ss].xcoord < -3) {
        OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu++;
      };
      OPL[valGetal[pp]][welkeOplossing(pp)][ss].valDraai = valDraai;
      int aantaldraai = 0;
      if ((blokje == TI) or (blokje == TS) or (blokje == TZ)) {
        if (random(100) < 60) {
          if (draai == 0) {
            valDraai = 1;
          }
          if (draai == 1) {
            valDraai = 0;
          }
          aantaldraai++;
        }
      } else if ((blokje != -1) and (blokje != 0) and (blokje != TO)) {
        if (random(100) < 40) {
          do {
            valDraai--;
            if (valDraai < 0) {
              valDraai = 3;
            }
          } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
        }
        if ((ss < OPLOS_STAPPEN[valGetal[pp]] - 3) and (blokje != TI)) {
          if (random(100) < 60) {
            do {
              valDraai--;
              if (valDraai < 0) {
                valDraai = 3;
              }
            } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
          }
        }
      }
      OPL[valGetal[pp]][welkeOplossing(pp)][ss].valDraai = valDraai;
    }
  }
}

void vDraaiEnSchuif32(int w1, int w2, int w3, int w4)
/* Procedure die voor de uitgangssituatie zorgt, voor wat betreft blokjes die tijdens hun val nog moeten draaien of schuiven. */
/* Deze is voor de verticale variant. En uiteraard is er ook een horizontaal broertje. */
{
  const int x = 0;
  const int y = 1;
  int appeltje, eitje, eiminimum;
  int valGetal[4] = { w1, w2, w3, w4 };
  int aantaldraai = 0;
  for (int pp = 0; pp < 4; pp++) {
    for (int ss = 0; ss < AANTALSTAPPEN; ss++) {
      int blokje = OPL[valGetal[pp]][welkeOplossing(pp)][ss].blokje;
      int draai = OPL[valGetal[pp]][welkeOplossing(pp)][ss].draai;
      int valDraai = OPL[valGetal[pp]][welkeOplossing(pp)][ss].draai;
      OPL[valGetal[pp]][welkeOplossing(pp)][ss].valXnu = 1 + random(6);
      OPL[valGetal[pp]][welkeOplossing(pp)][ss].valDraai = valDraai;
      if ((blokje == TI) or (blokje == TS) or (blokje == TZ)) {
        if (((pp > 1) and (random(100) < 70)) or ((pp < 2) and (random(100) < 90))) {
          if (draai == 0) {
            valDraai = 1;
          }
          if (draai == 1) {
            valDraai = 0;
          }
          aantaldraai++;
        }
      } else if ((blokje != -1) and (blokje != 0) and (blokje != TO)) {
        if (random(100) < 60) {
          do {
            valDraai--;
            if (valDraai < 0) {
              valDraai = 3;
            }
          } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
          aantaldraai++;
        }
        if (pp > 1) {
          if (random(100) < 50) {
            do {
              valDraai--;
              if (valDraai < 0) {
                valDraai = 3;
              }
            } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
            aantaldraai++;
          }
          if (random(100) < 50) {
            do {
              valDraai--;
              if (valDraai < 0) {
                valDraai = 3;
              }
            } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
            aantaldraai++;
          }
        } else if (ss < OPLOS_STAPPEN[valGetal[pp]] - 3) {
          if (random(100) < 70) {
            do {
              valDraai--;
              if (valDraai < 0) {
                valDraai = 3;
              }
            } while (tetrisBlokje[blokje][valDraai][0][0] == NM);
            aantaldraai++;
          }
        }
      }
      if (OPL[valGetal[pp]][welkeOplossing(pp)][ss].valDraai != valDraai) {
        OPL[valGetal[pp]][welkeOplossing(pp)][ss].valDraai = valDraai;
      }
    }
  }
}

int draaiKans16(int getal, int eitje, int stap) {
  int kans = 0;
  int plus = 3 * (13 - OPLOS_STAPPEN[getal]);
  switch (eitje) {
    case 14:
      kans = 0;
      break;
    case 13:
      kans = 30 + plus;
      break;
    case 12:
      kans = 60 + plus;
      break;
    case 11:
      kans = 40 + plus;
      break;
    case 10:
      kans = 70 + plus;
      break;
    case 9:
      kans = 80 + plus;
      break;
    default:
      kans = 100;
      break;
  }
  if (eitje > 14) {
    kans = 0;
  }
  if (stap > OPLOS_STAPPEN[getal] - 3) {
    if (eitje < 14) {
      kans = 50;
    }
    if (eitje < 12) {
      kans = 100;
    }
  }
  if (kans > 100) {
    kans = 100;
  }
  return kans;
}

int schuifKans16(int getal, int eitje, int stap) {
  int kans = 0;
  switch (eitje) {
    case 14:
      kans = 40;
      break;
    case 13:
      kans = 80;
      break;
    case 12:
      kans = 40;
      break;
    case 11:
      kans = 80;
      break;
    case 10:
      kans = 40;
      break;
    case 9:
      kans = 80;
      break;
  }
  if (eitje > 14) {
    kans = 0;
  }
  if (stap > OPLOS_STAPPEN[getal] - 3) {
    if (eitje < 13) {
      kans = kans + 20;
    }
  }
  if (eitje < 9) {
    kans = 100;
  }
  if (kans > 100) {
    kans = 100;
  }
  return kans;
}

int draaiKans32(int getal, int eitje, int stap) {
  int kans = 0;
  switch (eitje) {
    case 31:
      kans = 0;
      break;
    case 30:
      kans = 0;
      break;
    case 29:
      kans = 0;
      break;
    case 28:
      kans = 0;
      break;
    case 27:
      kans = 40;
      break;
    case 26:
      kans = 0;
      break;
    case 25:
      kans = 0;
      break;
    case 24:
      kans = 60;
      break;
    case 23:
      kans = 0;
      break;
    case 22:
      kans = 60;
      break;
    case 21:
      kans = 0;
      break;
    case 20:
      kans = 70;
      break;
    case 19:
      kans = 0;
      break;
    case 18:
      kans = 100;
      break;
    case 17:
      kans = 10;
      break;
    case 16:
      kans = 20;
      break;
    case 15:
      kans = 30;
      break;
    case 14:
      kans = 40;
      break;
    case 13:
      kans = 50;
      break;
    case 12:
      kans = 90;
      break;
    case 10:
      kans = 60;
      break;
    default:
      kans = 100;
      break;
  }
  if (eitje > 31) {
    kans = 0;
  }
  if (stap > OPLOS_STAPPEN[getal] - 3) {
    if (eitje < 29) {
      kans = 60;
    }
    if (eitje < 25) {
      kans = 100;
    }
  }

  return kans;
}

int schuifKans32(int eitje, int stap) {
  int kans = 0;
  switch (eitje) {
    case 30:
      kans = 0;
      break;
    case 29:
      kans = 0;
      break;
    case 28:
      kans = 10;
      break;
    case 27:
      kans = 80;
      break;
    case 26:
      kans = 10;
      break;
    case 25:
      kans = 60;
      break;
    case 24:
      kans = 10;
      break;
    case 23:
      kans = 80;
      break;
    case 22:
      kans = 10;
      break;
    case 21:
      kans = 60;
      break;
    case 20:
      kans = 10;
      break;
    case 19:
      kans = 60;
      break;
    case 18:
      kans = 10;
      break;
    case 17:
      kans = 80;
      break;
    case 16:
      kans = 10;
      break;
    case 15:
      kans = 60;
      break;
    case 14:
      kans = 80;
      break;
    case 13:
      kans = 80;
      break;
    case 12:
      kans = 80;
      break;
    case 10:
      kans = 80;
      break;
  }
  if ((eitje < 10) or (stap > 5)) {
    kans = 100;
  }
  return kans;
}

/* ********************************************************************************** */
/* Functies voor de Tetris Solver                                                     */
/* ********************************************************************************** */

boolean solverZoekNieuweStap(int positie, int getal, int stap, int regelsTotdusver)
/* Dit is het recursieve hart van de oplosprocedure. */
/* Met wat trucs erin om hem sneller te maken, en niet altijd dezelfde oplossing te krijgen. */
{
  if (stap == 0) {
    startRekenen = millis();
  }
  /* Met +3 en -3 om vaker startblokjes S, T en Z te krijgen. */
  int bbasis = random(AANTALBLOKJES + 3);
  if (bbasis >= AANTALBLOKJES) {
    bbasis = bbasis - 3;
  }
  for (int bdelta = 1; bdelta < AANTALBLOKJES; bdelta++) {
    int blokje = 1 + (bbasis + bdelta) % (AANTALBLOKJES - 1);
    if ((stap == 0) and ((blokje == TS) or (blokje == TZ))) {
      // doe niets
    } else {
      for (int draai = 0; draai < 4; draai++) {
        if (tetrisBlokje[blokje][draai][0][0] != NM) {
          int ry = regelsTotdusver + 1;
          while ((ry < CIJFERHOOGTE) and ((ry < regelsTotdusver + 3) /* or ( getal == LETTER_N ) */)) {
            int xbasis = random(CIJFERBREEDTE);
            for (int xdelta = 0; xdelta < CIJFERBREEDTE; xdelta++) {
              int rx = (xbasis + xdelta) % CIJFERBREEDTE;
              if (EVALUEERGETAL[rx][ry] == VAKJE_NOG_NIET) {
                bool blokjePast = solverPlaatsBlokje(stap, blokje, draai, rx, ry);
                if (blokjePast) {
                  if (solverEindOplossingGevonden(regelsTotdusver)) {
                    solverVulOplossing(positie, getal, stap);
                    return true;
                  } else {
                    if (millis() > timeOutMillis) {
                      solverVulOplossing(positie, getal, stap);
                      return true;
                    }
                    bool oplossingGevonden = solverZoekNieuweStap(positie, getal, stap + 1, regelsTotdusver);
                    if (oplossingGevonden) {
                      return true;
                    } else
                      solverHaalBlokjeWeerWeg(stap);
                  }
                }
              }
            }
            ry++;
          }
        }
      }
    }
  }
  return false;
}

void solverVulGetal(int waarmee)
/* Vul de evaluatiematrix met het getal dat je daarna door de solver opgelost wilt hebben. */
/* De vakjes met de waarde VAKJE_NOG_NIET moeten door de solver gevuld worden. */
/* De vakjes met VAKJE_VERBODEN.... tja, de naam zegt het al. */
{
  for (int cy = 0; cy < CIJFERHOOGTE; cy++) {
    for (int cx = 0; cx < CIJFERBREEDTE; cx++) {
      if (GETAL[waarmee][cx][cy] >= 0) {
        EVALUEERGETAL[cx][cy] = VAKJE_NOG_NIET;
      } else {
        EVALUEERGETAL[cx][cy] = VAKJE_VERBODEN;
      }
    }
  }
}

boolean solverPlaatsBlokje(int stap, int blokje, int draai, int xcoord, int ycoord)
/* Probeer een nieuw blokje in de evaluatiematrix te plaatsen. */
/* Geef aan de solver het resultaat terug: gelukt of niet. */
{
  const int x = 0;
  const int y = 1;
  boolean mislukt = false;
  /* Kunnen we de vakjes alle vier plaatsen, */
  /* - terwijl we binnen de lijntjes blijven */
  /* - en niet over een ander blokje heen plakken ? */
  for (int vakje = 0; vakje < 4; vakje++) {
    int vx = xcoord + tetrisBlokje[blokje][draai][vakje][x];
    int vy = ycoord + tetrisBlokje[blokje][draai][vakje][y];
    if ((vx < 0) or (vx >= CIJFERBREEDTE) or (vy < 0) or (vy >= CIJFERHOOGTE)) {
      mislukt = true;
    } else {
      if (EVALUEERGETAL[vx][vy] != VAKJE_NOG_NIET) {
        mislukt = true;
      }
    }
  }
  if (mislukt == true) {
    return false;
  }

  /* Volgende stap: zijn de randvoorwaardelijke vakjes onder dit blokje ook gevuld? */
  for (int tcx = -2; tcx < 4; tcx++) {
    int tcy = tetrisControle[blokje][draai][tcx + 2];
    if (tcy != NC) {
      if ((xcoord + tcx >= 0) and (xcoord + tcx < CIJFERBREEDTE) and (ycoord + tcy >= 0)) {
        while ((ycoord + tcy >= 0) and (EVALUEERGETAL[xcoord + tcx][ycoord + tcy] <= 0) and (!mislukt)) {
          if (EVALUEERGETAL[xcoord + tcx][ycoord + tcy] == VAKJE_NOG_NIET) {
            mislukt = true;
          }
          tcy--;
        }
      }
    }
  }
  if (mislukt == true) {
    return false;
  }
  /* Ok, het is gelukt, er is plek voor dit blokje */
  /* Plaats het blokje in de evaluatiematrix */
  for (int vakje = 0; vakje < 4; vakje++) {
    int vx = xcoord + tetrisBlokje[blokje][draai][vakje][x];
    int vy = ycoord + tetrisBlokje[blokje][draai][vakje][y];
    EVALUEERGETAL[vx][vy] = VAKJE_AAN;
  }
  /* En noteer dat we in deze stap dit blokje hebben geplaatst */
  EVALUEER_OPL[stap].blokje = blokje;
  EVALUEER_OPL[stap].draai = draai;
  EVALUEER_OPL[stap].xcoord = xcoord + tetrisBlokje[blokje][draai][0][x];
  EVALUEER_OPL[stap].ycoord = ycoord + tetrisBlokje[blokje][draai][0][y];
  /* Gelukt dus */
  return true;
}

void solverHaalBlokjeWeerWeg(int stap)
/* Om zo'n recursieve oplosser te kunnen laten werken, is het ook nodig om blokjes weer weg te kunnen halen uit de evaluatiematrix. */
{
  const int x = 0;
  const int y = 1;
  int blokje = EVALUEER_OPL[stap].blokje;
  int draai = EVALUEER_OPL[stap].draai;
  int xcoord = EVALUEER_OPL[stap].xcoord;
  int ycoord = EVALUEER_OPL[stap].ycoord;
  for (int vakje = 0; vakje < 4; vakje++) {
    int vx = xcoord + tetrisBlokje[blokje][draai][vakje][x];
    int vy = ycoord + tetrisBlokje[blokje][draai][vakje][y];
    EVALUEERGETAL[vx][vy] = VAKJE_NOG_NIET;
  }
  EVALUEER_OPL[stap].blokje = 0;
  EVALUEER_OPL[stap].draai = 0;
  EVALUEER_OPL[stap].xcoord = 0;
  EVALUEER_OPL[stap].ycoord = 0;
}

boolean solverEindOplossingGevonden(int &regelsTotdusver)
/* Voer de test uit: is het gelukt om de gehele evaluatiematrix te kunnen vullen? */
/* Vertel de solver of dat gelukt is, en tot welke regelhoogte de blokjes inmiddels gevuld zijn. */
{
  const int x = 0;
  const int y = 1;
  boolean eindOplossingGevonden = false;
  int iy = -1;
  boolean dezeRegelIsVol = true;
  while ((iy < CIJFERHOOGTE - 1) and (dezeRegelIsVol)) {
    iy++;
    for (int ix = 0; ix < CIJFERBREEDTE; ix++) {
      if (EVALUEERGETAL[ix][iy] == VAKJE_NOG_NIET) {
        dezeRegelIsVol = false;
      }
    }
    if (dezeRegelIsVol == true) {
      regelsTotdusver = iy;
    }
  }
  if ((dezeRegelIsVol == true) and (regelsTotdusver >= CIJFERHOOGTE - 1)) {
    eindOplossingGevonden = true;
  }
  return eindOplossingGevonden;
}

void solverVulOplossing(int positie, int getal, int stappenOplossing)
/* Als je de eindoplossing hebt gevonden, bewaar die dan. */
{
  for (int stap = 0; stap < stappenOplossing + 1; stap++) {
    /* De tweede dimensie geeft het volgnummer van de oplossing weer.
    /* 0 is de standaardoplossing */
    /* 1, 2, 3 en 4 zijn de oplossingen gevonden door de solver */
    /* die te gebruiken zijn voor getalposities 0 t/m (vandaar de +1) */
    OPL[getal][positie + 1][stap].blokje = EVALUEER_OPL[stap].blokje;
    OPL[getal][positie + 1][stap].draai = EVALUEER_OPL[stap].draai;
    OPL[getal][positie + 1][stap].xcoord = EVALUEER_OPL[stap].xcoord;
    OPL[getal][positie + 1][stap].ycoord = EVALUEER_OPL[stap].ycoord;
  }
  for (int stap = stappenOplossing + 1; stap < AANTALSTAPPEN; stap++) {
    /* Daarna even de rest van de matrix vullen, waarbij blokje = -1 belangrijk is. */
    /* Die geeft namelijk aan dat we het einde van de oplossing hebben bereikt */
    OPL[getal][positie + 1][stap].blokje = -1;
    EVALUEER_OPL[stap].blokje = -1;
    OPL[getal][positie + 1][stap].draai = DR000;
    OPL[getal][positie + 1][stap].xcoord = 0;
    OPL[getal][positie + 1][stap].ycoord = 0;
  }
}

/* ********************************************************************************** */
/* Functies voor de GameMode, spelen van het spel Tetris                              */
/* ********************************************************************************** */

void loopGameModus() {
  if (eerstekeer) {
    CIJFERS_VALLEN = false;
    clearMatrix();
    gameRandje(zonderH, WK_GROEN);
    gameLeegGameMatrix();
    gameNieuwRandomBlokje();
    gameZettenMogelijk = true;
    gameScore = 0;
    gameToonScore(zonderH, gameScore);
    eerstekeer = false;
  }
  bool kanVerderZakken = true;
  if (gameZettenMogelijk) {
    gameBlokjeVeeg();
    if (gameInput == GAME_INPUT_LEFT) {
      gameBlokjeNaarLinks();
    }
    if (gameInput == GAME_INPUT_RIGHT) {
      gameBlokjeNaarRechts();
    }
    if (gameInput == GAME_INPUT_TURN) {
      gameBlokjeDraai();
    }
    if (gameInput == GAME_INPUT_DROP) {
      kanVerderZakken = gameBlokjeDrop();
    }
    if (millis() > gameTijdOmTeZakken) {
      kanVerderZakken = gameBlokjeZak();
    }
    if (kanVerderZakken) {
      gameBlokjeToon();
    } else {
      /* Onderaan aangekomen */
      gameScore++;
      if (gameScore > highScore) {
        highScore = gameScore;
        storeddata.putInt("highScore", highScore);
      }
      gameVulGevuldeMatrixAan();
      gameControleerRegelCompleet();
      gameToonOpgelosteMatrixTotdusver();
      while (millis() < gameTijdOmTeZakken) { /* doe niets */
      }
      gameZettenMogelijk = gameNieuwRandomBlokje();
      gameToonScore(zonderH, gameScore);
    }
    matrix.show();
  } else {
    clearMatrix();
    gameToonScore(zonderH, gameScore);
    gameToonScore(metHigh, highScore);
    gameOver();
    matrix.show();
    delay(1000);
  }
}

void gameRandje(bool randMaat, int kleur) {
  int rr, rg, rb, startX;
  convertKleurToRGB(kleur, rr, rg, rb);
  rr = rr / 2;
  rg = rg / 2;
  rb = rb / 2;
  if (randMaat == zonderH) {
    startX = 5;
  } else {
    startX = 11;
  }
  for (int ix = startX; ix < MATRIX_X; ix++) {
    setPixelXY(ix, 0, rr, rg, rb);
    setPixelXY(ix, MATRIX_Y - 1, rr, rg, rb);
  }
  for (int iy = 0; iy < MATRIX_Y; iy++) {
    setPixelXY(startX, iy, rr, rg, rb);
    setPixelXY(MATRIX_X - 1, iy, rr, rg, rb);
  }
}

void gameLeegGameMatrix() {
  for (int hoogte = 0; hoogte < MAXHOOGTE; hoogte++) {
    for (int breedte = 0; breedte < MAXBREEDTE; breedte++) {
      GEVULDE_GAME_MATRIX[hoogte][breedte] = VAKJE_NOG_NIET;
    }
  }
}
bool gameNogZettenMogelijk() {
  return true;
}

boolean gameNieuwRandomBlokje() {
  bool blokjeOK = false;
  const int h = 0;
  const int b = 1;
  unsigned long probeerTimeOut = millis() + 1000;
  while ((!blokjeOK) and (millis() < probeerTimeOut)) {
    vallendBlokje.blokje = 1 + random(100) % (AANTALBLOKJES - 1);
    blokjeOK = true;
    vallendBlokje.draai = random(100) % 4;
    /* Voorkomen dat we foute draaien krijgen */
    if (tetrisBlokje[vallendBlokje.blokje][vallendBlokje.draai][0][h] == NM) {
      vallendBlokje.draai = vallendBlokje.draai % 2;
    }
    if (tetrisBlokje[vallendBlokje.blokje][vallendBlokje.draai][0][h] == NM) {
      vallendBlokje.draai = 0;
    }
    vallendBlokje.hoogte = MAXHOOGTE - 1;
    vallendBlokje.breedte = 1 + random(100) % (MAXBREEDTE - 1);
    vallendBlokje.kleur = vallendBlokje.blokje;
    for (int vakje = 0; vakje < 4; vakje++) {
      int pHoogte = vallendBlokje.hoogte + tetrisBlokje[vallendBlokje.blokje][vallendBlokje.draai][vakje][h];
      int hRuimte = vallendBlokje.hoogte - tetrisBlokje[vallendBlokje.blokje][vallendBlokje.draai][vakje][h];
      int pBreedte = vallendBlokje.breedte + tetrisBlokje[vallendBlokje.blokje][vallendBlokje.draai][vakje][b];
      if ((pHoogte >= NM) or (pBreedte >= NM)) {
        blokjeOK = false;
      } else if ((pBreedte < 1) or (pBreedte >= MAXBREEDTE - 1)) {
        blokjeOK = false;
      } else if (GEVULDE_GAME_MATRIX[hRuimte - 1][pBreedte] != VAKJE_NOG_NIET) {
        blokjeOK = false;
      }
    }
  }
  gameZakSnelheid = gameInitSnelheid;
  gameTijdOmTeZakken = millis() + gameZakSnelheid;
  return blokjeOK;
}

boolean gameBlokjeNaarRechts() {
  const int h = 0;
  const int b = 1;
  gameInput = GAME_INPUT_NONE;
  nextInputPossible = millis() + 100;
  for (int vakje = 0; vakje < 4; vakje++) {
    int pBlokje = vallendBlokje.blokje;
    int pDraai = vallendBlokje.draai;
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte + 1 + tetrisBlokje[pBlokje][pDraai][vakje][b];
    if (pHoogte <= 0) {
      return false;
    }
    if ((pBreedte < 0) or (pBreedte >= MAXBREEDTE)) {
      return false;
    }
    if (GEVULDE_GAME_MATRIX[pHoogte][pBreedte] != 0) {
      return false;
    }
  }
  vallendBlokje.breedte++;
  return true;
}

boolean gameBlokjeNaarLinks() {
  const int h = 0;
  const int b = 1;
  gameInput = GAME_INPUT_NONE;
  nextInputPossible = millis() + 100;
  for (int vakje = 0; vakje < 4; vakje++) {
    int pBlokje = vallendBlokje.blokje;
    int pDraai = vallendBlokje.draai;
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte - 1 + tetrisBlokje[pBlokje][pDraai][vakje][b];
    if (pHoogte <= 0) {
      return false;
    }
    if ((pBreedte < 0) or (pBreedte >= MAXBREEDTE)) {
      return false;
    }
    if (GEVULDE_GAME_MATRIX[pHoogte][pBreedte] != 0) {
      return false;
    }
  }
  vallendBlokje.breedte--;
  return true;
}

boolean gameBlokjeDraaiMogelijk(int beweegOpzij, int &nieuweDraai) {
  const int h = 0;
  const int b = 1;
  int pBlokje, pDraai;
  for (int vakje = 0; vakje < 4; vakje++) {
    pBlokje = vallendBlokje.blokje;
    pDraai = vallendBlokje.draai + 1;
    if (pDraai > 3) {
      pDraai = 0;
    }
    if (tetrisBlokje[pBlokje][pDraai][vakje][h] == NM) {
      pDraai = 0;
    }
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte + tetrisBlokje[pBlokje][pDraai][vakje][b] + beweegOpzij;
    if (pHoogte <= 0) {
      return false;
    }
    if ((pBreedte < 0) or (pBreedte >= MAXBREEDTE)) {
      return false;
    }
    if (GEVULDE_GAME_MATRIX[pHoogte][pBreedte] != 0) {
      return false;
    }
  }
  /* als je hier gekomen bent zonder eruit te knallen wegens return false, kun je het blokje draaien */
  nieuweDraai = pDraai;
  return true;
}

void gameBlokjeDraai() {
  int nieuweDraai;
  if (gameBlokjeDraaiMogelijk(0, nieuweDraai)) {
    vallendBlokje.draai = nieuweDraai;
  } else {
    /* Als het niet lukt het blokje in de huidige kolom te draaien, probeer het dan 1, 2 of 3 kolommen ernaast */
    /* Die derde kolom is eigenlijk alleen voor het I-blokje, maar spelers waarderen dit wellicht ook voor andere blokjes */
    int schuif = 1;
    boolean tochNogGevonden = false;
    while ((schuif < 4) and (!tochNogGevonden)) {
      if (gameBlokjeDraaiMogelijk(schuif, nieuweDraai)) {
        vallendBlokje.breedte = vallendBlokje.breedte + schuif;
        vallendBlokje.draai = nieuweDraai;
        tochNogGevonden = true;
      } else if (gameBlokjeDraaiMogelijk(-schuif, nieuweDraai)) {
        vallendBlokje.breedte = vallendBlokje.breedte - schuif;
        vallendBlokje.draai = nieuweDraai;
        tochNogGevonden = true;
      }
      schuif++;
    }
  }
  gameInput = GAME_INPUT_NONE;
  nextInputPossible = millis() + 100;
}

bool gameBlokjeDrop() {
  gameTijdOmTeZakken = millis();
  gameInput = GAME_INPUT_NONE;
  nextInputPossible = millis() + 20;
  return true;
}

boolean gameBlokjeZak() {
  const int h = 0;
  const int b = 1;
  bool kanNogVerder = true;
  if (millis() > gameTijdOmTeZakken) {
    /* Zijn we al beneden ? Zo ja, knal eruit. */
    if (vallendBlokje.hoogte <= 0) {
      return false;
    }
    for (int vakje = 0; vakje < 4; vakje++) {
      int pBlokje = vallendBlokje.blokje;
      int pDraai = vallendBlokje.draai;
      int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
      if (pHoogte <= 0) {
        return false;
      }
    }
    /* Zo nee, dan gaan we een vakje naar beneden */
    /* En test of we nu wél beneden zijn aangekomen of er reeds een gevuld vakje zit in de matrix */
    for (int vakje = 0; vakje < 4; vakje++) {
      int pBlokje = vallendBlokje.blokje;
      int pDraai = vallendBlokje.draai;
      int pHoogte = vallendBlokje.hoogte - 1 + tetrisBlokje[pBlokje][pDraai][vakje][h];
      int pBreedte = vallendBlokje.breedte + tetrisBlokje[pBlokje][pDraai][vakje][b];
      if (pHoogte < 0) {
        kanNogVerder = false;
      }
      if ((pHoogte < MAXHOOGTE) and (GEVULDE_GAME_MATRIX[pHoogte][pBreedte] != VAKJE_NOG_NIET)) {
        kanNogVerder = false;
      }
    }
    gameTijdOmTeZakken = millis() + gameZakSnelheid;
  }
  if (kanNogVerder == false) {
  } else {
    vallendBlokje.hoogte = vallendBlokje.hoogte - 1;
  }
  return kanNogVerder;
}

void gameBlokjeVeeg() {
  const int h = 0;
  const int b = 1;
  for (int vakje = 0; vakje < 4; vakje++) {
    int pBlokje = vallendBlokje.blokje;
    int pDraai = vallendBlokje.draai;
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte + tetrisBlokje[pBlokje][pDraai][vakje][b];
    setPixelHB(pHoogte, pBreedte, 0, 0, 0);
  }
}

void gameBlokjeToon() {
  const int h = 0;
  const int b = 1;
  int bkr, bkg, bkb;
  int guidelineColor = guidelineColorMap[vallendBlokje.blokje];
  convertKleurToRGB(guidelineColor, bkr, bkg, bkb);
  for (int vakje = 0; vakje < 4; vakje++) {
    int pBlokje = vallendBlokje.blokje;
    int pDraai = vallendBlokje.draai;
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte + tetrisBlokje[pBlokje][pDraai][vakje][b];
    setPixelHB(pHoogte, pBreedte, bkr, bkg, bkb);
  }
}

void gameVulGevuldeMatrixAan() {
  const int h = 0;
  const int b = 1;
  for (int vakje = 0; vakje < 4; vakje++) {
    int pBlokje = vallendBlokje.blokje;
    int pDraai = vallendBlokje.draai;
    int pHoogte = vallendBlokje.hoogte + tetrisBlokje[pBlokje][pDraai][vakje][h];
    int pBreedte = vallendBlokje.breedte + tetrisBlokje[pBlokje][pDraai][vakje][b];
    GEVULDE_GAME_MATRIX[pHoogte][pBreedte] = guidelineColorMap[vallendBlokje.blokje];
  }
}

void gameToonOpgelosteMatrixTotdusver() {
  const int h = 0;
  const int b = 1;
  int bkr, bkg, bkb;
  for (int hoogte = 0; hoogte < MAXHOOGTE; hoogte++) {
    for (int breedte = 0; breedte < MAXBREEDTE; breedte++) {
      convertKleurToRGB(GEVULDE_GAME_MATRIX[hoogte][breedte], bkr, bkg, bkb);
      setPixelHB(hoogte, breedte, bkr, bkg, bkb);
    }
  }
}

void gameControleerRegelCompleet() {
  for (int hoogte = vallendBlokje.hoogte + 3; hoogte >= vallendBlokje.hoogte - 2; hoogte--) {
    bool regelHelemaalVol = true;
    for (int breedte = 0; breedte < MAXBREEDTE; breedte++) {
      if (GEVULDE_GAME_MATRIX[hoogte][breedte] == VAKJE_NOG_NIET) {
        regelHelemaalVol = false;
      }
    }
    if (regelHelemaalVol == true) {
      for (int cb = 0; cb < MAXBREEDTE; cb++) {
        for (int collapse = hoogte; collapse < MAXHOOGTE - 1; collapse++) {
          GEVULDE_GAME_MATRIX[collapse][cb] = GEVULDE_GAME_MATRIX[collapse + 1][cb];
        }
        GEVULDE_GAME_MATRIX[MAXHOOGTE - 1][cb] = VAKJE_NOG_NIET;
      }
      gameScore = gameScore + 3 + hoogte;
      if (gameInitSnelheid > 25) {
        gameInitSnelheid = gameInitSnelheid - 10;
      }
    }
  }
}
/* ********************************************************************************** */
/* Functies voor het bepalen van de tijd                                              */
/* ********************************************************************************** */

// splits data by seperator and allows us to parse data out of ordered strings.
String getValue(String data, char separator, int index) {
  int found = 0;
  int strIndex[] = { 0, -1 };
  int maxIndex = data.length() - 1;
  for (int i = 0; i <= maxIndex && found <= index; i++) {
    if (data.charAt(i) == separator || i == maxIndex) {
      found++;
      strIndex[0] = strIndex[1] + 1;
      strIndex[1] = (i == maxIndex) ? i + 1 : i;
    }
  }
  return found > index ? data.substring(strIndex[0], strIndex[1]) : "";
}

/* Uitlezen GPS module */
bool readGPSmodule() {
  bool tijdOpgehaald = false;
  /* lees data vanaf de GPS module, indien die er is */
  while (Serial1.available() and (tijdOpgehaald == false)) {
    char currentChar = Serial1.read();
    // Serial.print(currentChar);
    /* Als het teken een regelovergang is, gaan we kijken of het interessant is wat we hiervoor binnen hebben gekregen */
    if (currentChar == '\n') {
      /* En het is interessant indien de string een NMEA GPRMC of GNRMC regel bevat */
      /* Die komen 1 keer per seconde. Voor dit soort klokken is dat ruim voldoende */
      /* Theoretisch zou je ook met GPGGA's kunnen werken, maar dan moet je die GPS-module kunnen configureren */
      /* En dat is met tot dusver nog niet gelukt */
      if ((getValue(gpsInputData, ',', 0).equals("$GPRMC")) or (getValue(gpsInputData, ',', 0).equals("$GNRMC"))) {
        /* Parsing tijd informatie */
        /* Formaat van de tijdinformatie is HHMMSS, haal de uren, minuten en seconden eruit */
        gpsTimeString = getValue(gpsInputData, ',', 1);
        gpsHour = gpsTimeString.substring(0, 2).toInt();
        gpsMinutes = gpsTimeString.substring(2, 4).toInt();
        gpsSeconds = gpsTimeString.substring(4, 6).toInt();
        // Serial.println("Current Time uncorrected. Hour: " + String(gpsHour) + " Minute: " + String(gpsMinutes)+ " Second: " + String(gpsSeconds));

        /* Aanpassen aan de juiste tijzone. Alleen geschikt voor hele uren. */
        /* Indien je een tijdzone met een half uur hebt, moet dit nog worden aangepast */
        gpsHour += gmtOffset;

        /* Parsing datum informatie */
        gpsDateString = getValue(gpsInputData, ',', 9);
        gpsDay = gpsDateString.substring(0, 2).toInt();
        gpsMonth = gpsDateString.substring(2, 4).toInt();
        gpsYear = gpsDateString.substring(4, 6).toInt();

        /* Zomertijd functie */
        if (ishetZomertijd(gpsDay, gpsMonth, gpsYear, gpsHour)) {
          gpsHour += zomertijdOffset;
        }

        /* Zorgen dat je niet over de daggrens gaat */
        if (gpsHour < 0) {
          gpsHour = 24 + gpsHour;
        }
        if (gpsHour > 23) {
          gpsHour = gpsHour - 24;
        }

        // Serial.println("Current Day from GPS: " + String(gpsDay) + " Month: " + String(gpsMonth)  + " Year: " + String(gpsYear));
        // Serial.println("Current Time corrected for TimeZone & Zomertijd.    Hour: " + String(gpsHour) + " Minute: " + String(gpsMinutes)+ " Second: " + String(gpsSeconds));
        if (gpsYear > 24) {
          tijdOpgehaald = true;
        }
      }
      /* Klaar met parsen van deze regel. Input string weggooien, ruimte maken voor een nieuwe */
      gpsInputData = "";
    } else {
      /* Wat we hebben binnengekregen is geen regelovergang. Voeg het teken toe aan de inputstring. */
      gpsInputData += currentChar;
    }
  }
  return tijdOpgehaald;
}

/* Zorgen dat er geen oude meuk meer in de GPS buffer staat */
void gooiGPSbufferLeeg() {
  while (Serial1.available()) {
    char currentChar = Serial1.read();
    /* Niet parsen. Input string weggooien. */
    gpsInputData = "";
  }
}

/* Deze is bedoeld om de RTC bij te werken met de actuele tijd vanaf de GPS ontvanger */
void updateTimeOnRTC() {
  /* Tijd ophalen via GPS*/
  Serial.print("UpdateTimeOnRTC. Ophalen tijd via GPS.... ");
  gooiGPSbufferLeeg();
  bool gpsTijdGelukt = false;
  gpsYear = 19;
  stopGpsProberen = millis() + duurGpsPoging;
  while ((!gpsTijdGelukt) and (millis() < stopGpsProberen)) {
    gpsTijdGelukt = readGPSmodule();
    if (gpsTijdGelukt) {
      Serial.print(" GPS OK ");
    }
  }
  /* GPS gelukt? Dan neem tijd over in RTC-module */
  if ((gpsYear > 24) and (gpsYear < 39)) {
    /* Uitgezen GPS-variabelen in hulpvariabelen stoppen */
    int se = gpsSeconds;
    int mi = gpsMinutes;
    int ho = gpsHour;
    int da = gpsDay;
    int mo = gpsMonth;
    int ye = gpsYear;
    /* RTC updaten */
    Serial.println(" GELUKT.");
    Serial.print("RTC-module bijwerken met deze tijd : ");
    Serial.print(da);
    Serial.print("-");
    Serial.print(mo);
    Serial.print("-20");
    Serial.print(ye);
    Serial.print("  ");
    if (ho < 10) {
      Serial.print("0");
    }
    Serial.print(ho);
    Serial.print(":");
    if (mi < 10) {
      Serial.print("0");
    }
    Serial.print(mi);
    Serial.print(":");
    if (se < 10) {
      Serial.print("0");
    }
    Serial.println(se);
    rtc.adjust(DateTime(ye, mo, da, ho, mi, se));
    initDisplay(WK_GROEN);
    delay(2000);
    fadeColor = true;
    fadeStart = millis() + 2000;
    refreshNuNodig = true;
    fadeOutStep = 0;
    fadeLaag = LAAG_ONDER;
    /* Vanaf nu normale ververs frequentie */
    verversIedere = ververs_normaal;
  } else {
    getTimeFromRTC();
    /* Als het ophalen van de tijd via GPS mislukt is, hoe staat het dan met de RTC-tijd? */
    /* Indien we die ook (nog) niet hebben, reset dan de ESP */
    if (timeYear < 2025) {
      Serial.println(" MISLUKT. ");
      Serial.println("Ook geen RTC tijd beschikbaar. Herstarten. Over 20 seconden nog een keer proberen.");
      initDisplay(WK_ROOD);
      delay(20000);
      ESP.restart();
    } else {
      /* Indien we al wel een RTC-tijd hebben, gaan we gewoon met die RTC-tijd door */
      Serial.println(" MISLUKT. ");
      Serial.println("Wel RTC tijd beschikbaar. Doorgaan met RTC-tijd.");
      initDisplay(WK_MAGENTA);
      delay(3000);
      fadeColor = true;
      fadeStart = millis() + 2000;
      refreshNuNodig = true;
      fadeOutStep = 0;
      fadeLaag = LAAG_ONDER;
      /* Vanaf nu vaker proberen te verversen, want we willen toch de GPS-tijd hebben */
      /* Is het ophalen van de tijd via GPS vaker mislukt, dan loopt die ververstijd steeds op */
      if (verversIedere == ververs_normaal) {
        ververs_vaak = ververs_start;
      } else if (verversIedere < ververs_normaal) {
        ververs_vaak = ververs_vaak + ververs_start;
      }
      verversIedere = ververs_vaak;
      if (verversIedere > ververs_normaal) {
        verversIedere = ververs_normaal;
      }
    }
  }
  /* Netjes afsluiten */
  vorigeVerversing = millis();
  getTimeFromRTC();
  Serial.print("RTC tijd is nu ");
  Serial.print(timeDay);
  Serial.print("-");
  Serial.print(timeMonth);
  Serial.print("-");
  Serial.print(timeYear);
  Serial.print("  ");
  if (timeHour < 10) {
    Serial.print("0");
  }
  Serial.print(timeHour);
  Serial.print(":");
  if (timeMinutes < 10) {
    Serial.print("0");
  }
  Serial.print(timeMinutes);
  Serial.print(":");
  if (timeSeconds < 10) {
    Serial.print("0");
  }
  Serial.println(timeSeconds);
}

bool sync_RTC_nodig() {
  bool moetenWeSyncen = false;
  /* Sync nodig vanwege stroomverlies van de RTC module */
  if (rtc.lostPower()) {
    Serial.println("Timesync nodig wegens stroomverlies van de RTC module");
    moetenWeSyncen = true;
  }
  /* Wisseldatum zomertijd? */
  if (vakerVerversenZomertijd(timeDay, timeMonth, timeYear - 2000, timeHour)) {
    verversIedere = ververs_zomertijd;
  }

  /* Normale sync als de verversingstijd is verstreken */
  if ((vorigeVerversing > verversIedere) and (millis() < verversIedere)) {
    vorigeVerversing = 0;
  }
  if (millis() > 4000000000) {
    vorigeVerversing = 0;
  }
  if (millis() > vorigeVerversing + verversIedere) {
    Serial.println("Timesync nodig wegens verstrijking van de verversingstermijn");
    if (verversIedere == ververs_zomertijd)
      Serial.println("Zomertijd/wintertijd wisseldag");
    moetenWeSyncen = true;
  }
  return moetenWeSyncen;
}

void getTimeFromRTC() {
  /* Haal de tijd op uit de RTC module. */
  DateTime now = rtc.now();
  /* En stop de tijd in globale variabelen */
  timeSeconds = now.second();
  timeMinutes = now.minute();
  timeHour = now.hour();
  timeWeekday = now.dayOfTheWeek();
  timeDay = now.day();
  timeMonth = now.month();
  timeYear = now.year();
}

bool vakerVerversenZomertijd(int dagnr, int maand, int jaar, int hour)
/* Dit is de VERBETERDE versie waarin de FOUT vanaf 2036 is OPGELOST */
{
  bool vaker = false;
  int datumyymmdd = jaar * 10000 + maand * 100 + dagnr;
  if ((datumyymmdd == 260329) or (datumyymmdd == 261025) or (datumyymmdd == 270328) or (datumyymmdd == 271031) or (datumyymmdd == 280326) or (datumyymmdd == 281029) or (datumyymmdd == 290325) or (datumyymmdd == 291028) or (datumyymmdd == 300331) or (datumyymmdd == 301027) or (datumyymmdd == 310330) or (datumyymmdd == 311026) or (datumyymmdd == 320328) or (datumyymmdd == 321031) or (datumyymmdd == 330327) or (datumyymmdd == 331030) or (datumyymmdd == 340326) or (datumyymmdd == 341029) or (datumyymmdd == 350325) or (datumyymmdd == 351028) or (datumyymmdd == 360330) or (datumyymmdd == 361026) or (datumyymmdd == 370329) or (datumyymmdd == 371025) or (datumyymmdd == 380328) or (datumyymmdd == 381031) or (datumyymmdd == 390327) or (datumyymmdd == 391030) or (datumyymmdd == 400325) or (datumyymmdd == 401028) or (datumyymmdd == 410331) or (datumyymmdd == 411027) or (datumyymmdd == 420330) or (datumyymmdd == 421036) or (datumyymmdd == 430329) or (datumyymmdd == 431035)) {
    vaker = true;
  }
  return vaker;
}

bool ishetZomertijd(int dagnr, int maand, int jaar, int hour)
/* Dit is de VERBETERDE versie waarin de FOUT vanaf 2036 is OPGELOST */
{
  /* geeft TRUE als het zomertijd is en je dus nog een uur bij de tijd moet optellen */
  bool zomertijd = false;
  int datumyymmdd = jaar * 10000 + maand * 100 + dagnr;
  int begindag, einddag;

  switch (jaar) {
    case 26:
      begindag = 260329;
      einddag = 261025;
      break;
    case 27:
      begindag = 270328;
      einddag = 271031;
      break;
    case 28:
      begindag = 280326;
      einddag = 281029;
      break;
    case 29:
      begindag = 290325;
      einddag = 291028;
      break;
    case 30:
      begindag = 300331;
      einddag = 301027;
      break;
    case 31:
      begindag = 310330;
      einddag = 311026;
      break;
    case 32:
      begindag = 320328;
      einddag = 321031;
      break;
    case 33:
      begindag = 330327;
      einddag = 331030;
      break;
    case 34:
      begindag = 340326;
      einddag = 341029;
      break;
    case 35:
      begindag = 350325;
      einddag = 351028;
      break;
    case 36:
      begindag = 360330;
      einddag = 361026;
      break;
    case 37:
      begindag = 370329;
      einddag = 371025;
      break;
    case 38:
      begindag = 380328;
      einddag = 381031;
      break;
    case 39:
      begindag = 390327;
      einddag = 391030;
      break;
    case 40:
      begindag = 400325;
      einddag = 401028;
      break;
    case 41:
      begindag = 410331;
      einddag = 411027;
      break;
    case 42:
      begindag = 420330;
      einddag = 421026;
      break;
    case 43:
      begindag = 430329;
      einddag = 431025;
      break;
  }
  if (datumyymmdd < begindag) {
    zomertijd = false;
  } else if (datumyymmdd == begindag) {
    if (hour < 2) {
      zomertijd = false;
    } else {
      zomertijd = true;
    }
  } else if (datumyymmdd < einddag) {
    zomertijd = true;
  } else if (datumyymmdd == einddag) {
    if (hour < 3) {
      zomertijd = true;
    } else {
      zomertijd = false;
    }
  } else {
    zomertijd = false;
  }
  return zomertijd;
}