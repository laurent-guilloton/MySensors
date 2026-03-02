/**
 * Centrale d'irrigation
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.1 - 2018-04-26: Création du sketch initial
 *
 * DESCRIPTION
 *
 *
 * Sketch gérant la mesure de la température et de l'humidité ambiante et l'activation de 8 électro-vannes.
 * Les données sont visibles sur l'écran I2C
 * Toutes les Datas sont exploitables via mysensors
 *
 */

// Enable debug prints to serial monitor
#define MY_DEBUG

// Enable and select radio type attached
#define MY_RADIO_RF24

// Define the NRF24 Channel
#define MY_RF24_CHANNEL (76)

// ID du noeud
#define MY_NODE_ID 26

/* Activation de la fonction répéteur (car alimenté) */
#define MY_REPEATER_FEATURE

/* Déclaration des librairies */

//#include "Arduino.h"
#include <SPI.h>
#include <MySensors.h>
#include <Wire.h>
#include "I2C_LCD.h"
#include "SHT31.h"
#include "Arduino.h"

I2C_LCD LCD;
uint8_t I2C_LCD_ADDRESS = 0x51;

SHT31 sht31 = SHT31();

const int verrou = 6; // PIN D6
const int donnee = 7; // PIN D7
const int horloge = 5; // PIN D5

/* Variables globales */
#define RELAY_ON 1  // GPIO value to write to turn on attached relay
#define RELAY_OFF 0 // GPIO value to write to turn off attached relay

// initialisation des constantes
unsigned long SLEEP_TIME = 60000; // Sleep time between reads (in milliseconds)
unsigned long lastRefreshTime = 0; // Use this to implement a non-blocking delay function

float Temperature;
float Humidity;

float lastTemp;
float lastHum;
int lastEV;

#define CHILD_ID_HUM 0
#define CHILD_ID_TEMP 1
#define CHILD_ID_EV 2


MyMessage msgHum(CHILD_ID_HUM, V_HUM);
MyMessage msgTemp(CHILD_ID_TEMP, V_TEMP);
MyMessage msgEV(CHILD_ID_EV, V_VAR1);

void updateDisplay(float temp, float hum, int EV);

void before()
{
	// Initialisation du ???
		pinMode(verrou, OUTPUT);
		pinMode(donnee, OUTPUT);
		pinMode(horloge, OUTPUT);

		// initialisation des EV à ALL_OFF
		digitalWrite(verrou, LOW);
		shiftOut(donnee, horloge, MSBFIRST, 255);
		digitalWrite(verrou, HIGH);
		lastEV=0;
		send(msgEV.set(0));
}

void presentation()
{
	// Send the sketch version information to the gateway
	sendSketchInfo("Centrale_Irrigation", "1.1");

	// Register all sensors to gw (they will be created as child devices)
	present(CHILD_ID_HUM, S_HUM);
	present(CHILD_ID_TEMP, S_TEMP);
	present(CHILD_ID_EV, S_CUSTOM);
}

//The setup function is called once at startup of the sketch
void setup()
{

/*	// Verifier le pullup ??
	pinMode(verrou, OUTPUT);
	pinMode(donnee, OUTPUT);
	pinMode(horloge, OUTPUT);

	// initialisation des EV à ALL_OFF
	digitalWrite(verrou, LOW);
	shiftOut(donnee, horloge, MSBFIRST, 255);
	digitalWrite(verrou, HIGH);
	lastEV=0;
	send(msgEV.set(0));*/

	Serial.begin(115200);
	Wire.begin();
	sht31.begin();

	// on déclare les broches en sortie
		LCD.CleanAll(WHITE);    //Clean the screen with black or white.
		delay(1000);            //Delay for 1s.

		//8*16 font size, auto new line, black character on white back ground.
		LCD.FontModeConf(Font_8x16_1, FM_ANL_AAA, BLACK_BAC);



	// Affichage température à l'initialisation
	Temperature = sht31.getTemperature();
	lastTemp = Temperature;
	Humidity = sht31.getHumidity();
	lastHum = Humidity;
	send(msgTemp.set(Temperature, 1));
	send(msgHum.set(Humidity, 1));

	updateDisplay(lastTemp, lastHum, lastEV);
}

// The loop function is called in an endless loop
void loop()
{
	boolean needRefresh = (millis() - lastRefreshTime) > SLEEP_TIME;
	if (needRefresh)
	{
		lastRefreshTime = millis();
		Temperature = sht31.getTemperature();
		if (isnan(Temperature)) {
			Serial.println("Failed reading temperature from sensor");
		} else if (Temperature != lastTemp) {
			lastTemp = Temperature;
			send(msgTemp.set(Temperature, 1));
		}
		Humidity = sht31.getHumidity();
		if (isnan(Humidity)) {
			Serial.println("Failed reading humidity from sensor");
		} else if (Humidity != lastHum) {
			lastHum = Humidity;
			send(msgHum.set(Humidity, 1));
		}
		updateDisplay(lastTemp, lastHum, lastEV);
	}
}

void receive(const MyMessage &message)
{
	// We only expect one type of message from controller. But we better check anyway.
	if (message.type==V_VAR1)
	{
		int val = atoi(message.data);
		if(message.sensor==CHILD_ID_EV)
		{
			if(val==0)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 255);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}

			else if(val==1)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 127);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==2)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 191);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==3)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 223);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==4)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 239);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==5)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 247);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==6)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 251);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==7)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 253);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			else if(val==8)
			{
				// on commence par mettre le verrou
				digitalWrite(verrou, LOW);
				// on envoie la donnée
				shiftOut(donnee, horloge, MSBFIRST, 254);
				// et on relache le verrou pour mettre à jour les données
				digitalWrite(verrou, HIGH);
				lastEV=val;
				send(msgEV.set(val));
			}
			updateDisplay(lastTemp, lastHum, lastEV);
		}
	}
}

void updateDisplay(float temp, float hum, int EV)
{
	//Set the start coordinate.
	LCD.CharGotoXY(0,16);

	//Print string on I2C_LCD.
	LCD.print("Temp: ");
	//Print float on I2C_LCD.
	LCD.print(temp, 1);
	LCD.println("`C");

	LCD.print("Hum: ");
	//Print float on I2C_LCD.
	LCD.print(hum, 1);
	LCD.println("%");

	LCD.print("EV en cours: ");
	//Print int on I2C_LCD.
	LCD.println(EV);
}
