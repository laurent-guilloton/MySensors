/**
 * Chaudière v5.0
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.2 - 2022-09-13: Création du sketch initialit
 *
 * DESCRIPTION
 *
 * Sketch gérant la régulation de la chaudière GRETEL v3.0
 *
 */

// Initialisation des variables de configuration du noeud MySensors
#define MY_DEBUG
#define MY_RADIO_RF24
#define MY_RF24_CHANNEL (76)
#define MY_NODE_ID 222
#define MY_REPEATER_FEATURE
#define MY_TRANSPORT_WAIT_READY_MS 30000 // Si la Gateway n'est pas trouvé au bout de 1 minutes, on lance le setup puis le loop

// Inclusion des librairies
#include "Arduino.h"
#include <MySensors.h>
#include <SPI.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <EEPROM.h>
#include <avr/wdt.h> // Librairie de prise en compte du Watchdog

// définition du brochage matériel
#define RE1_PIN 2
#define RE2_PIN 3
#define RE3_PIN 4
#define RE1_STATE_PIN 5
#define RE2_STATE_PIN 6
#define RE3_STATE_PIN 7

#define CIRCULATOR_PIN A0       // Voir les pins numériques restants
#define CIRCULATOR_STATE_PIN A1 // Voir les pins numériques restants

#define ONE_WIRE_BUS A4 // Connecté en A4

// initialisation des constantes de temps
unsigned long SLEEP_TIME = 60000;          // 1 minute
unsigned long CALCULATION_TIME = 120000;   // 2 minutes
unsigned long TEMPORISATION_RELAIS = 5000; // 5s d'attente entre le couplage des relais en mode manuel (à répéter 3 fois pour 15s)
unsigned long last_SLEEP_TIME = 0;         // Use this to implement a non-blocking delay function
unsigned long last_CALCULATION_TIME = 0;   // Use this to implement a non-blocking delay function
const unsigned long ONE_DAY = 24ul * 60ul * 60ul * 1000ul;
const unsigned long FOUR_DAY = 4ul * 24ul * 60ul * 60ul * 1000ul;
const unsigned long ONE_WEEK = 7ul * ONE_DAY;

bool needRefresh = 0;     // Boolean pour savoir si on relance la mesure de température
bool needCalculation = 0; // Boolean pour savoir si on doit relancer le calcul
bool ack = false;
int i = 0;

bool AUTOMATIQUE = 1;

// Définition des variables du programme
float T_AMB = 0;
float T_EXT = 0;
float T_EAU_RETOUR = 0;
float T_EAU_DEPART = 0;
float T_EAU_DESIRE = 0;
bool MODE = AUTOMATIQUE;  // 0 : Manuel , 1: Autonome
int CHAUFFE_STATUS = 0;   // Nombre d'éléments chauffants [0-1-2-3]
int ORDRE_CHAUFFE = 0;    // Nombre d'éléments chauffants demandés [0-1-2-3]
float T_NON_CHAUFFE = 19; // Température extérieure à partir de laquelle on arrête de chauffer
float T_CONSIGNE = 20;    // Température ambiante désirée en °C
float HYSTERESIS = 0.6;   // Hysteresis de Température d'eau autour de la loi d'eau
float PENTE = 0.45;       // Pente d'accroissement de la loi d'eau
float T_PARALLELE = -2.5; // Initialisation de T_PARALLELE
float ECART_T = 0.3;      // Initialisation du delta_T faisant tomber un corp de chauffe
bool RE1_STATE = 0;
bool RE2_STATE = 0;
bool RE3_STATE = 0;
bool CIRCULATOR_STATE = 0;
int RE_STATE = 0;
float T_APPORT = 0;    // Réglage apport gratuit
float DELTA_T_EAU = 0; // Variable calculant la différence de température d'eau entre calculée et mesurée
int REBOOT_COUNT = 0;
bool ORDRE_REBOOT = 0;
bool CIRCULATOR = 0;

// Définition des variables mémoires
float Last_T_AMB = 0;
float Last_T_EXT = 0;
float Last_T_EAU_RETOUR = 0;
float Last_T_EAU_DEPART = 0;
float Last_T_EAU_DESIRE = 0;
int Last_CHAUFFE_STATUS = 10;
int last_RE_STATE = 10;
int last_CIRCULATOR_STATE = 0;

// Définition des Sensor_ID Mysensors
#define CHILD_ID_T_AMB 0
#define CHILD_ID_T_EXT 5
#define CHILD_ID_T_EAU_RETOUR 10
#define CHILD_ID_T_EAU_DEPART 15
#define CHILD_ID_T_EAU_DESIRE 20   // Loi d'eau calculée
#define CHILD_ID_T_CONSIGNE 25     // Valeur de la consigne de la température
#define CHILD_ID_T_NON_CHAUFFE 30  // initialiser a 20°C
#define CHILD_ID_MODE 35           // 0 : Autonome, 1: Manuel
#define CHILD_ID_CHAUFFE_STATUS 40 // Nombre d'éléments chauffants [0-1-2-3]
#define CHILD_ID_ORDRE_CHAUFFE 45  //
#define CHILD_ID_PENTE 50          // initialiser à 0.75
#define CHILD_ID_T_PARALLELE 55    // initialiser à 0°C
#define CHILD_ID_HYSTERESIS 60
#define CHILD_ID_ECART_T 65
#define CHILD_ID_RE_STATE 70
#define CHILD_ID_REBOOT_COUNT 75
#define CHILD_ID_ORDRE_REBOOT 80
#define CHILD_ID_CIRCULATOR 85
#define CHILD_ID_CIRCULATOR_STATE 90

// Définition des messages échangés
MyMessage msgTempAmb(CHILD_ID_T_AMB, V_TEMP);
MyMessage msgTempExt(CHILD_ID_T_EXT, V_TEMP);
MyMessage msgTempEauRetour(CHILD_ID_T_EAU_RETOUR, V_TEMP);
MyMessage msgTempEauDepart(CHILD_ID_T_EAU_DEPART, V_TEMP);
MyMessage msgTempEauDesire(CHILD_ID_T_EAU_DESIRE, V_TEMP);
MyMessage msgTempConsigne(CHILD_ID_T_CONSIGNE, V_VAR1);
MyMessage msgTempNonChauffe(CHILD_ID_T_NON_CHAUFFE, V_VAR1);
MyMessage msgMode(CHILD_ID_MODE, V_STATUS);
MyMessage msgChauffeStatus(CHILD_ID_CHAUFFE_STATUS, V_VAR1);
MyMessage msgOrdreChauffe(CHILD_ID_ORDRE_CHAUFFE, V_VAR1);
MyMessage msgPente(CHILD_ID_PENTE, V_VAR1);
MyMessage msgTParallele(CHILD_ID_T_PARALLELE, V_VAR1);
MyMessage msgHysteresis(CHILD_ID_HYSTERESIS, V_VAR1);
MyMessage msgEcartT(CHILD_ID_ECART_T, V_VAR1);
MyMessage msgReState(CHILD_ID_RE_STATE, V_VAR1);
MyMessage msgRebootCount(CHILD_ID_REBOOT_COUNT, V_VAR3);
MyMessage msgOrdreReboot(CHILD_ID_ORDRE_REBOOT, V_STATUS);
MyMessage msgCirculator(CHILD_ID_CIRCULATOR, V_STATUS);
MyMessage msgCirculatorState(CHILD_ID_CIRCULATOR_STATE, V_STATUS);

/* Paramétrage de la mesure OneWire */

// Définition du bus OneWire
OneWire ds(ONE_WIRE_BUS);
DallasTemperature sensors(&ds);

// Adresses des capteurs de température DS18B20
const byte SENSOR_TAMB_ADRESS[] = {0x28, 0x37, 0xF2, 0x1A, 0x0E, 0x00, 0x00, 0x84};
const byte SENSOR_TEXT_ADDRESS[] = {0x28, 0xB0, 0x32, 0x1A, 0x0E, 0x00, 0x00, 0xC9};
const byte SENSOR_T_EAU_RETOUR_ADDRESS[] = {0x28, 0x8C, 0xD4, 0xB2, 0x0C, 0x00, 0x00, 0xE5};
const byte SENSOR_T_EAU_DEPART_ADDRESS[] = {0x28, 0x4D, 0xE6, 0xB5, 0x0C, 0x00, 0x00, 0xCC};

// Prototype de fonction
bool reception_ack();
void Reboot_Function();

void presentation()
{
  // Send the sketch version information to the gateway
  sendSketchInfo("Chaudiere", "5.0");

  // Register all sensors to gw (they will be created as child devices)
  present(CHILD_ID_T_AMB, S_TEMP);
  present(CHILD_ID_T_EXT, S_TEMP);
  present(CHILD_ID_T_EAU_RETOUR, S_TEMP);
  present(CHILD_ID_T_EAU_DEPART, S_TEMP);
  present(CHILD_ID_T_EAU_DESIRE, S_TEMP);
  present(CHILD_ID_T_CONSIGNE, S_CUSTOM);
  present(CHILD_ID_T_NON_CHAUFFE, S_CUSTOM);
  present(CHILD_ID_MODE, S_BINARY);
  present(CHILD_ID_CHAUFFE_STATUS, S_CUSTOM);
  present(CHILD_ID_ORDRE_CHAUFFE, S_CUSTOM);
  present(CHILD_ID_PENTE, S_CUSTOM);
  present(CHILD_ID_T_PARALLELE, S_CUSTOM);
  present(CHILD_ID_HYSTERESIS, S_CUSTOM);
  present(CHILD_ID_ECART_T, S_CUSTOM);
  present(CHILD_ID_RE_STATE, S_CUSTOM);
  present(CHILD_ID_REBOOT_COUNT, S_CUSTOM);
  present(CHILD_ID_ORDRE_REBOOT, S_BINARY);
  present(CHILD_ID_CIRCULATOR, S_BINARY);
  present(CHILD_ID_CIRCULATOR_STATE, S_BINARY);
}

void setup()
{
  // Démarrage du bus OneWire et changement de résolution
  sensors.begin();
  sensors.setResolution(10);

  // Définition des PINs digitales Corps de chauffe
  pinMode(RE1_PIN, OUTPUT);
  pinMode(RE2_PIN, OUTPUT);
  pinMode(RE3_PIN, OUTPUT);
  pinMode(CIRCULATOR_PIN, OUTPUT);

  // Définition des PINs digitales de retour d'état Corps de chauffe
  pinMode(RE1_STATE_PIN, INPUT_PULLUP);
  pinMode(RE2_STATE_PIN, INPUT_PULLUP);
  pinMode(RE3_STATE_PIN, INPUT_PULLUP);
  pinMode(CIRCULATOR_STATE_PIN, INPUT_PULLUP);

  digitalWrite(RE1_STATE_PIN, HIGH);
  digitalWrite(RE2_STATE_PIN, HIGH);
  digitalWrite(RE3_STATE_PIN, HIGH);
  digitalWrite(CIRCULATOR_STATE_PIN, HIGH);

  /*
    // Ecriture des données stockées en EEPROM
    EEPROM.put(CHILD_ID_MODE, MODE);
    EEPROM.put(CHILD_ID_T_CONSIGNE, T_CONSIGNE);
    EEPROM.put(CHILD_ID_T_NON_CHAUFFE, T_NON_CHAUFFE);
    EEPROM.put(CHILD_ID_PENTE, PENTE);
    EEPROM.put(CHILD_ID_T_PARALLELE, T_PARALLELE);
    EEPROM.put(CHILD_ID_HYSTERESIS, HYSTERESIS);
    EEPROM.put(CHILD_ID_ECART_T, ECART_T);
    EEPROM.put(CHILD_ID_REBOOT_COUNT, REBOOT_COUNT);
    */

  // Lecture des données stockées en EEPROM
  EEPROM.get(CHILD_ID_MODE, MODE);
  EEPROM.get(CHILD_ID_T_CONSIGNE, T_CONSIGNE);
  EEPROM.get(CHILD_ID_T_NON_CHAUFFE, T_NON_CHAUFFE);
  EEPROM.get(CHILD_ID_PENTE, PENTE);
  EEPROM.get(CHILD_ID_T_PARALLELE, T_PARALLELE);
  EEPROM.get(CHILD_ID_HYSTERESIS, HYSTERESIS);
  EEPROM.get(CHILD_ID_ECART_T, ECART_T);
  EEPROM.get(CHILD_ID_CIRCULATOR, CIRCULATOR);
  // Incrémentation du compteur de reboot
  EEPROM.get(CHILD_ID_REBOOT_COUNT, REBOOT_COUNT);
  REBOOT_COUNT++;
  EEPROM.put(CHILD_ID_REBOOT_COUNT, REBOOT_COUNT);
  ORDRE_REBOOT = 0;
  // Envoie des différentes configuration a Jeedom
  send(msgMode.set(MODE));
  wait(100);
  send(msgTempConsigne.set(T_CONSIGNE, 1));
  wait(100);
  send(msgTempNonChauffe.set(T_NON_CHAUFFE, 1));
  wait(100);
  send(msgPente.set(PENTE, 2));
  wait(100);
  send(msgTParallele.set(T_PARALLELE, 1));
  wait(100);
  send(msgHysteresis.set(HYSTERESIS, 1));
  wait(100);
  send(msgEcartT.set(ECART_T, 1));
  wait(100);
  send(msgChauffeStatus.set(CHAUFFE_STATUS));
  wait(100);
  send(msgOrdreChauffe.set(ORDRE_CHAUFFE));
  wait(100);
  send(msgRebootCount.set(REBOOT_COUNT));
  wait(100);
  send(msgOrdreReboot.set(ORDRE_REBOOT));
  wait(100);
  send(msgCirculator.set(CIRCULATOR));
  wait(100);

  wdt_enable(WDTO_8S);
  wdt_reset();
  Serial.println("Setup réalisé");
}

void loop()
{
  Reboot_Function();

  // Lancement du cycle de mesure de température
  if ((unsigned long)(millis() - last_SLEEP_TIME) > SLEEP_TIME)
  {
    last_SLEEP_TIME = millis();
    Serial.println("Mesure température");

    /* Lit les températures des trois capteurs */
    sensors.requestTemperatures();

    wait(1000);

    T_EXT = sensors.getTempC(SENSOR_TEXT_ADDRESS);
    T_AMB = sensors.getTempC(SENSOR_TAMB_ADRESS);
    T_EAU_DEPART = sensors.getTempC(SENSOR_T_EAU_DEPART_ADDRESS);
    T_EAU_RETOUR = sensors.getTempC(SENSOR_T_EAU_RETOUR_ADDRESS);

    // Teste si les températures ont changé puis envois si besoin au superviseur
    if (T_AMB != Last_T_AMB)
    {
      Last_T_AMB = T_AMB;
      send(msgTempAmb.set(T_AMB, 1));
      wait(100);
    }
    if (T_EXT != Last_T_EXT)
    {
      Last_T_EXT = T_EXT;
      send(msgTempExt.set(T_EXT, 1));
      wait(100);
    }
    if (T_EAU_RETOUR != Last_T_EAU_RETOUR)
    {
      Last_T_EAU_RETOUR = T_EAU_RETOUR;
      send(msgTempEauRetour.set(T_EAU_RETOUR, 1));
      wait(100);
    }
    if (T_EAU_DEPART != Last_T_EAU_DEPART)
    {
      Last_T_EAU_DEPART = T_EAU_DEPART;
      send(msgTempEauDepart.set(T_EAU_DEPART, 1));
      wait(100);
    }

    //  Envoie des températures toutes les 15 minutes si pas de changement
    if (i >= 15)
    {
      send(msgTempAmb.set(T_AMB, 1));
      wait(100);
      send(msgTempExt.set(T_EXT, 1));
      wait(100);
      send(msgTempEauRetour.set(T_EAU_RETOUR, 1));
      wait(100);
      send(msgTempEauDepart.set(T_EAU_DEPART, 1));
      wait(100);
      i = 0;
    }

    // Calcul de la loi d'eau
    /*  Prise en compte de l'apport :La température ambiante est comparé au limiteur.
        Si la température ambiante est supérieure au réglage, le régulateur réduit la température d’eau pour soustraire
        les apports gratuits à la consommation. Si la température ambiante est inférieure au réglage, la sonde intérieure
        n’a aucune influence.
    */
    T_APPORT = T_AMB - T_CONSIGNE;

    if (T_APPORT >= 0)
    {
      T_EAU_DESIRE = PENTE * (T_CONSIGNE - T_APPORT - T_EXT) + (T_CONSIGNE + T_PARALLELE);
    }
    else
    {
      T_EAU_DESIRE = PENTE * (T_CONSIGNE - T_EXT) + (T_CONSIGNE + T_PARALLELE);
    }
    send(msgTempEauDesire.set(T_EAU_DESIRE, 1));
    wait(100);
    i++;
  }

  wdt_reset();
  // Calcul du nombre de corps de chauffe
  if (MODE == AUTOMATIQUE) // Mode Automatique
  {
    DELTA_T_EAU = (T_EAU_DESIRE - T_EAU_RETOUR); // Attention l'arduino actuelle utilise T_EAU_RETOUR à la place de T_EAU_DEPART

    // Calcul de la puissance de chauffe sur 4 Niveaux de corps de chauffe (0, 1, 2, 3)
    /*
        La sonde d’eau transmet la température d'eau du chauffage au régulateur qui commande la source de chaleur
        pour obtenir la température d’eau calculée.
        Si la puissance de la 1ère source est insuffisante, le régulateur commande la 2ème source et ainsi de suite.
    */

    if ((unsigned long)(millis() - last_CALCULATION_TIME) > CALCULATION_TIME)
    {
      last_CALCULATION_TIME = millis();
      Serial.println("Calcul CHAUFFE_STATUS demandé");

      if (((DELTA_T_EAU <= (-HYSTERESIS)) || ((T_EXT - T_NON_CHAUFFE) >= 0) || (T_AMB >= (T_CONSIGNE + ECART_T))) && CHAUFFE_STATUS > 0)
      {
        CHAUFFE_STATUS = CHAUFFE_STATUS - 1;
      }
      else if (DELTA_T_EAU >= HYSTERESIS && CHAUFFE_STATUS < 3)
      {
        CHAUFFE_STATUS = CHAUFFE_STATUS + 1;
      }
    }
  }
  else
  {
    CHAUFFE_STATUS = ORDRE_CHAUFFE;
  }
  wdt_reset();
  // Amorçage des corps de chauffe
  if (CHAUFFE_STATUS != Last_CHAUFFE_STATUS)
  {
    if (CHAUFFE_STATUS > Last_CHAUFFE_STATUS)
    {
      switch (CHAUFFE_STATUS)
      {
      case 0:
        digitalWrite(RE1_PIN, LOW);
        digitalWrite(RE2_PIN, LOW);
        digitalWrite(RE3_PIN, LOW);
        break;

      case 1:
        digitalWrite(RE1_PIN, HIGH);
        digitalWrite(RE2_PIN, LOW);
        digitalWrite(RE3_PIN, LOW);
        break;

      case 2:
        digitalWrite(RE1_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, HIGH);
        digitalWrite(RE3_PIN, LOW);
        break;

      case 3:
        digitalWrite(RE1_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE3_PIN, HIGH);
        break;
      }
    }

    if (CHAUFFE_STATUS < Last_CHAUFFE_STATUS)
    {
      switch (CHAUFFE_STATUS)
      {
      case 0:
        digitalWrite(RE1_PIN, LOW);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, LOW);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE3_PIN, LOW);
        break;

      case 1:
        digitalWrite(RE1_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, LOW);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE3_PIN, LOW);
        break;

      case 2:
        digitalWrite(RE1_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE3_PIN, LOW);
        break;

      case 3:
        digitalWrite(RE1_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE2_PIN, HIGH);
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        wait(TEMPORISATION_RELAIS);
        wdt_reset();
        digitalWrite(RE3_PIN, HIGH);
        break;
      }
    }
    for (int i = 0; i < 3; i++)
    {
      send(msgChauffeStatus.set(CHAUFFE_STATUS), true);
      if (reception_ack())
      {
        break; // sortie boucle for
      }
    }
    Last_CHAUFFE_STATUS = CHAUFFE_STATUS;
    // EEPROM.put(CHILD_ID_CHAUFFE_STATUS, CHAUFFE_STATUS); // Beaucoup trop d'écriture en EEPROM (l'enlever);
  }
  wdt_reset();

  // Gestion du retour d'état des rampes de chauffe
  RE1_STATE = digitalRead(RE1_STATE_PIN);
  RE2_STATE = digitalRead(RE2_STATE_PIN);
  RE3_STATE = digitalRead(RE3_STATE_PIN);
  CIRCULATOR_STATE = digitalRead(CIRCULATOR_STATE_PIN);
  RE_STATE = 0;

  if (RE1_STATE == LOW)
  {
    RE_STATE = 1;
  }
  if (RE2_STATE == LOW)
  {
    RE_STATE = 2;
  }
  if (RE3_STATE == LOW)
  {
    RE_STATE = 3;
  }

  if (RE_STATE != last_RE_STATE)
  {
    for (int i = 0; i < 3; i++)
    {
      send(msgReState.set(RE_STATE), true);
      if (reception_ack())
      {
        break; // sortie boucle for
      }
    }
    EEPROM.put(CHILD_ID_RE_STATE, RE_STATE);
    last_RE_STATE = RE_STATE;
  }
  wdt_reset();
  if (CIRCULATOR_STATE != last_CIRCULATOR_STATE)
    for (int i = 0; i < 3; i++)
    {
      send(msgCirculatorState.set(CIRCULATOR_STATE), true);
      if (reception_ack())
      {
        break; // sortie boucle for
      }
      EEPROM.put(CHILD_ID_CIRCULATOR_STATE, CIRCULATOR_STATE);
      last_CIRCULATOR_STATE = CIRCULATOR_STATE;
    }
  wdt_reset();
}

/** Fonction de récupération des données issues de la domotique **/
void receive(const MyMessage &message)
{
  uint8_t type = message.type;
  uint8_t sensor = message.sensor;

  if (message.isEcho())
  {
    ack = true;
    // Serial.println("This is an écho from gateway");
  }

  else if (type == V_STATUS)
  {
    // Récupération du mode de fonctionnement via Jeedom (1 :Auto / 0: Manuel)
    if (sensor == CHILD_ID_MODE)
    {
      MODE = message.getBool();
      EEPROM.put(CHILD_ID_MODE, MODE);
      send(msgMode.set(MODE));
    }
    else if (sensor == CHILD_ID_ORDRE_REBOOT)
    {
      ORDRE_REBOOT = message.getBool();
      send(msgOrdreReboot.set(ORDRE_REBOOT));
    }
    else if (sensor == CHILD_ID_CIRCULATOR)
    {
      CIRCULATOR = message.getBool();
      send(msgCirculator.set(CIRCULATOR));
    }
  }
  else if (type == V_VAR1)
  {
    // Récupération de la Température de consigne via Jeedom (18-26)
    if (sensor == CHILD_ID_T_CONSIGNE)
    {
      T_CONSIGNE = message.getFloat();
      EEPROM.put(CHILD_ID_T_CONSIGNE, T_CONSIGNE);
      send(msgTempConsigne.set(T_CONSIGNE, 1));
    }
    // Récupération de la température du limiteur
    else if (sensor == CHILD_ID_T_NON_CHAUFFE)
    {
      T_NON_CHAUFFE = message.getFloat();
      EEPROM.put(CHILD_ID_T_NON_CHAUFFE, T_NON_CHAUFFE);
      send(msgTempNonChauffe.set(T_NON_CHAUFFE, 1));
    }
    // Récupération du nombre de corps de chauffe
    else if (sensor == CHILD_ID_ORDRE_CHAUFFE)
    {
      ORDRE_CHAUFFE = message.getInt();
      EEPROM.put(CHILD_ID_ORDRE_CHAUFFE, ORDRE_CHAUFFE);
      send(msgOrdreChauffe.set(ORDRE_CHAUFFE));
    }
    // Récupération de la pente de chauffe via Jeedom (0.5-2)
    else if (sensor == CHILD_ID_PENTE)
    {
      PENTE = message.getFloat();
      EEPROM.put(CHILD_ID_PENTE, PENTE);
      send(msgPente.set(PENTE, 2));
    }
    // Récupération de la pente de chauffe via Jeedom (0.5-2)
    else if (sensor == CHILD_ID_T_PARALLELE)
    {
      T_PARALLELE = message.getFloat();
      EEPROM.put(CHILD_ID_T_PARALLELE, T_PARALLELE);
      send(msgTParallele.set(T_PARALLELE, 1));
    }
    // Récupération de l'hysteresis via Jeedom (0-5)
    else if (sensor == CHILD_ID_HYSTERESIS)
    {
      HYSTERESIS = message.getFloat();
      EEPROM.put(CHILD_ID_HYSTERESIS, HYSTERESIS);
      send(msgHysteresis.set(HYSTERESIS, 1));
    }
    // Récupération du DeltaT via Jeedom (0-5)
    else if (sensor == CHILD_ID_ECART_T)
    {
      ECART_T = message.getFloat();
      EEPROM.put(CHILD_ID_ECART_T, ECART_T);
      send(msgEcartT.set(ECART_T, 1));
    }
  }
  wdt_reset();
}

/* ======================================================================
Function: reception_ack
// attend la réception
// sortie au bout de 2 secondes si pas de reception
====================================================================== */
bool reception_ack()
{
  unsigned long previousMillis = 0;
  unsigned long interval = 2000; // 2 secondes
  previousMillis = millis();
  ack = false;
  while (!ack)
  {
    wait(1);
    if ((unsigned long)(millis() - previousMillis) >= interval)
    {               // regarde si timeout
      return false; // sortie sur timeout
    }
  }
  wdt_reset();
  return true;
}

/* ======================================================================
Function: Reboot_Function
// Gère le reboot journalier ou sur ordre de Jeedom
====================================================================== */
void Reboot_Function()
{
  if ((millis() > ONE_DAY)) // Reboot du système hebdomadaire
  {
    for (;;)
      ;
  }
  else if (ORDRE_REBOOT == 1) // Envoi d'ORDRE_REBOOT par Jeedom si plus de communication depuis 20 minutes (configurer dans le plugin WatchDog de Jeedom)
  {
    for (;;)
      ;
  }
}