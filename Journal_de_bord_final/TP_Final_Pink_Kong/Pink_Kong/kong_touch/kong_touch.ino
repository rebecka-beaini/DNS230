#include <Adafruit_CircuitPlayground.h>

// Valeurs de base (sans toucher) des pastilles, mesurées au démarrage
// puis ajustées lentement pendant que personne ne touche (contre la dérive)
int baseA1 = 0;
int baseA7 = 0;

// Augmentation par rapport à la valeur de base nécessaire pour détecter un toucher.
// Augmente ce nombre (ex. 400) si le singe réagit tout seul,
// diminue-le (ex. 150) s'il ne détecte pas les touchers légers.
const int TOUCH_OFFSET = 400;

// Nombre de lectures consécutives nécessaires pour confirmer un toucher
// (ou son relâchement). Évite les faux déclenchements brefs.
const int NB_LECTURES = 4;

// Mettre à true pour voir les valeurs dans le moniteur série (pour régler le seuil).
// Remettre à false ensuite, sinon la page web reçoit du texte inutile.
const bool AFFICHER_VALEURS = false;

// Compteurs de lectures consécutives au-dessus du seuil
int compteA1 = 0;
int compteA7 = 0;

// États confirmés des pastilles (touchée ou non)
bool pressedA1 = false;
bool pressedA7 = false;

// États du tour précédent, pour n'envoyer qu'un message par toucher
bool wasPressedA1 = false;
bool wasPressedA7 = false;

// Mesure les valeurs de base (ne pas toucher les pastilles pendant ce temps)
void calibrer() {
  delay(1000); // Laisse le temps aux capteurs tactiles de se stabiliser
  long sommeA1 = 0;
  long sommeA7 = 0;
  for (int i = 0; i < 20; i++) {
    sommeA1 += CircuitPlayground.readCap(A1);
    sommeA7 += CircuitPlayground.readCap(A7);
    delay(10);
  }
  baseA1 = sommeA1 / 20;
  baseA7 = sommeA7 / 20;
  compteA1 = 0;
  compteA7 = 0;
  pressedA1 = false;
  pressedA7 = false;
}

// Décide si une pastille est touchée, avec confirmation sur plusieurs lectures.
// Ajuste aussi lentement la valeur de base quand la pastille est au repos.
bool traiterPastille(int valeur, int &base, int &compteur, bool etatActuel) {
  bool auDessus = valeur > (base + TOUCH_OFFSET);

  if (auDessus) {
    if (compteur < NB_LECTURES) compteur++;
  } else {
    if (compteur > 0) compteur--;
  }

  // Au repos et loin du seuil : la base suit doucement les changements
  // (humidité, température...). Les vrais touchers ne la déplacent pas.
  if (compteur == 0 && valeur < base + (TOUCH_OFFSET / 2)) {
    base = base + (valeur - base) / 50;
  }

  if (compteur >= NB_LECTURES) return true;   // toucher confirmé
  if (compteur == 0) return false;            // relâchement confirmé
  return etatActuel;                          // entre les deux : on ne change rien
}

void setup() {
  Serial.begin(115200);
  CircuitPlayground.begin();

  // Calibrage au démarrage (NE PAS toucher les pastilles)
  calibrer();
}

void loop() {
  // Le bouton gauche de la carte relance le calibrage
  if (CircuitPlayground.leftButton()) {
    CircuitPlayground.clearPixels();
    calibrer();
  }

  // Lecture des valeurs tactiles actuelles
  int touchA1 = CircuitPlayground.readCap(A1);
  int touchA7 = CircuitPlayground.readCap(A7);

  if (AFFICHER_VALEURS) {
    Serial.print("A1: "); Serial.print(touchA1);
    Serial.print(" (base "); Serial.print(baseA1); Serial.print(")   ");
    Serial.print("A7: "); Serial.print(touchA7);
    Serial.print(" (base "); Serial.print(baseA7); Serial.println(")");
  }

  // Vérifie quelles pastilles sont touchées
  pressedA1 = traiterPastille(touchA1, baseA1, compteA1, pressedA1);
  pressedA7 = traiterPastille(touchA7, baseA7, compteA7, pressedA7);

  if (pressedA1) {
    // Pastille A1 (OUI) : anneau vert + note Do4 (262 Hz)
    setAllPixels(0, 255, 0);
    CircuitPlayground.playTone(262, 50);
  }
  else if (pressedA7) {
    // Pastille A7 (NON) : anneau rouge + note Do5 (523 Hz)
    setAllPixels(255, 0, 0);
    CircuitPlayground.playTone(523, 50);
  }
  else {
    // Aucune pastille touchée : on éteint l'anneau
    CircuitPlayground.clearPixels();
  }

  // Envoie un message au site web seulement au début d'un toucher
  if (pressedA1 && !wasPressedA1) {
    Serial.println("Oui");
  }
  else if (pressedA7 && !wasPressedA7) {
    Serial.println("Non");
  }

  wasPressedA1 = pressedA1;
  wasPressedA7 = pressedA7;

  delay(20); // Petit délai de stabilité
}

// Fonction utilitaire : applique une même couleur aux 10 NeoPixels
void setAllPixels(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < 10; i++) {
    CircuitPlayground.setPixelColor(i, r, g, b);
  }
}
