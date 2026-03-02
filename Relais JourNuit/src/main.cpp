/**
 * Programme Relais Jour/Nuit
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.2 - 2022-09-13: Création du sketch initial
 *
 * DESCRIPTION
 *
 * Sketch gérant le circuit Relais Jour/Nuit
 *
 */

// Initialisation des variables de configuration du noeud MySensors
#define MY_DEBUG
#define MY_RADIO_RF24
#define MY_SOFTSPI
#define MY_RF24_CE_PIN        9
#define MY_RF24_CS_PIN        10
#define MY_SOFT_SPI_SCK_PIN   13
#define MY_SOFT_SPI_MISO_PIN  12
#define MY_SOFT_SPI_MOSI_PIN  11
#define MY_RF24_CHANNEL (76)
#define MY_NODE_ID 230
#define MY_REPEATER_FEATURE
#define MY_TRANSPORT_WAIT_READY_MS 30000 // Si la Gateway n'est pas trouvé au bout de 30 secondes, on lance le setup puis le loop

// Inclusion des librairies
#include "Arduino.h"
#include <MySensors.h>
#include <Bounce2.h>
#include <SPI.h>
#include <EEPROM.h>
#include <avr/wdt.h> // Librairie de prise en compte du Watchdog

Bounce debouncer = Bounce();
int oldValue = 0;
bool state;

// définition du brochage matériel
#define LINKY_STATE_PIN 2
#define RE_PIN 3
#define RE_STATE_PIN 5
#define CHILD_ID_MODE 15 // 0 : OFF, 1 : ON, 2 : Automatique
#define CHILD_ID_RE_STATE 5
#define CHILD_ID_LINKY_STATE 10

int MODE = 2;         // 0 : OFF, 1 : ON, 2 : Automatique
bool LINKY_STATE = 0; // Etat du contact Linky
bool RE_STATE = 0;    // Etat du retour Relais
int last_LINKY_STATE = 10;
int last_RE_STATE = 10;
int last_MODE = 10;

// Définition des messages échangés
MyMessage msgMode(CHILD_ID_MODE, V_VAR1);
MyMessage msgLinkyState(CHILD_ID_LINKY_STATE, V_STATUS);
MyMessage msgReState(CHILD_ID_RE_STATE, V_STATUS);

void presentation()
{
  // Send the sketch version information to the gateway
  sendSketchInfo("Relais Jour/Nuit", "1.0");

  // Register all sensors to gw (they will be created as child devices)
  present(CHILD_ID_MODE, S_CUSTOM);
  present(CHILD_ID_RE_STATE, S_CUSTOM);
  present(CHILD_ID_LINKY_STATE, S_CUSTOM);
}

void setup()
{
  pinMode(RE_PIN, OUTPUT);
  pinMode(RE_STATE_PIN, INPUT_PULLUP);
  pinMode(LINKY_STATE_PIN, INPUT_PULLUP);

  digitalWrite(RE_PIN, LOW);
  digitalWrite(RE_STATE_PIN, HIGH);
  digitalWrite(LINKY_STATE_PIN, HIGH);

  // Lecture des données stockées en EEPROM
  // EEPROM.put(CHILD_ID_MODE, MODE); // initialisation de la mémoire
  EEPROM.get(CHILD_ID_MODE, MODE);

  Serial.print("MODE = ");
  Serial.println(MODE);
  // Envoie des différentes configuration a Jeedom
  send(msgMode.set(MODE));

  // Activation du WatchDog
  wdt_enable(WDTO_8S);
  wdt_reset();

  Serial.println("Setup réalisé");
}

void loop()
{
  // Vérification de l'état du contact Linky
  LINKY_STATE = digitalRead(LINKY_STATE_PIN);
  if (LINKY_STATE != last_LINKY_STATE)
  {
    Serial.print("Contact Linky :");
    Serial.println(LINKY_STATE);
    send(msgLinkyState.set(LINKY_STATE));
  }

  // Vérification du retour d'état relais
  RE_STATE = digitalRead(RE_STATE_PIN);
  if (RE_STATE != last_RE_STATE)
  {
    Serial.print("Etat Relais :");
    Serial.println(RE_STATE);
    send(msgReState.set(RE_STATE));
    last_RE_STATE = RE_STATE;
  }

  // Sélection du mode de fonctionnement
  if ((MODE != last_MODE) || (LINKY_STATE != last_LINKY_STATE))
  {
    Serial.println("Entrée dans le selecteur de fonctionnement");
    if (MODE == 0) // On force le Relais jour/nuit en Off
    {
      Serial.println("Mode Off");
      digitalWrite(RE_PIN, LOW);
    }
    else if (MODE == 1) // On force le Relais jour/nuit en On
    {
      Serial.println("Mode On");
      digitalWrite(RE_PIN, HIGH);
    }
    else if (MODE == 2) // Le Relais jour/nuit en automatique (fonction de l'état du contact Linky)
    {
      Serial.println("Mode Auto");
      if (LINKY_STATE == LOW)
      {
        digitalWrite(RE_PIN, HIGH);
      }
      else
      {
        digitalWrite(RE_PIN, LOW);
      }
    }
    last_MODE = MODE;
    last_LINKY_STATE = LINKY_STATE;
  }
  wdt_reset();
}

/** Fonction de récupération des données issues de la domotique **/
void receive(const MyMessage &message)
{
  uint8_t type = message.type;
  uint8_t sensor = message.sensor;

  if (type == V_VAR1)
  {
    // Récupération du mode de fonctionnement via Jeedom (0 :OFF / 1: ON / 2 : Automatique)
    if (sensor == CHILD_ID_MODE)
    {
      MODE = message.getInt();
      EEPROM.put(CHILD_ID_MODE, MODE);
      send(msgMode.set(MODE));
    }
  }
}