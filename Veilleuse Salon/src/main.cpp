/**
 * MySensors_Veilleuse_Salon
 *
 *********************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.1 - 2017-10-24: Création du sketch initial
 * Version 1.2 - 2017-11-05: Modification des types de variables et du mode réveil
 * Version 1.3 - 2020-07-22: Modification de la structure du programme pour meilleure prise en compte des réveils
 *
 * DESCRIPTION
 *
 * MySensors_Veilleuse est un sketch d'une veilleuse connectée
 * utilisant un strip WS2812B et pilotable via Jeedom.
 *
 */

// Enable debug prints to serial monitor
#define MY_DEBUG

// Enable and select radio type attached
#define MY_RADIO_RF24

// Define the NRF24 Channel
#define MY_RF24_CHANNEL (76)

// ID du noeud
#define MY_NODE_ID 3 //(Salon)

// Enable repeater functionality for this node
#define MY_REPEATER_FEATURE

#include "Arduino.h"
#include <MySensors.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include <TH02_dev.h>
#include <EEPROM.h>

/* Bloc de configuration du strip RGB */
#define STRIP_PIN 6		  // Arduino Digital I/O pin number for first relay (second on pin+1 etc)
#define NUMBER_OF_LEDS 30 // Total number of attached relays
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUMBER_OF_LEDS, STRIP_PIN, NEO_GRB + NEO_KHZ800);

// initialisation des constantes
unsigned long SLEEP_TIME = 60000;  // Sleep time between reads (in milliseconds)
unsigned long lastRefreshTime = 0; // Use this to implement a non-blocking delay function
float lastTemp;
float lastHum;

int indent = 0;

// Fonction de réglage
int MODE = 0;
uint32_t COLOR = 4915327;
int BRIGHTNESS = 255;
int LUM_MAX = 255;
unsigned long TEMPO_ITERATION = 20;
int NB_ITERATION = 8;

bool RGB_CHANGE = 0;
bool MODE_CHANGE = 0;

int ALARM_ITERATION = 0;
unsigned long lastAlarmRefreshTime = 0;	  // Use this to implement a non-blocking delay function
unsigned long lastRainbowRefreshTime = 0; // Use this to implement a non-blocking delay function

/* Bloc de création des Id et message Mysensors */
// ID des capteurs sur le noeud
#define CHILD_ID_MODE 0		  // Identificateur du mode d'utilisation
#define CHILD_ID_RGB 5		  // Identificateur de la couleur RGB (0xFFFFFF)
#define CHILD_ID_BRIGHTNESS 10 // Identificateur de la luminosité
#define CHILD_ID_TEMP 15		  // Identificateur de la température
#define CHILD_ID_HUM 20		  // Identificateur de l'humidité
#define CHILD_ID_LUM_MAX 25
#define CHILD_ID_TEMPO_ITERATION 30
#define CHILD_ID_NB_ITERATION 35

// Message MySensors
MyMessage msgMode(CHILD_ID_MODE, V_VAR1);
MyMessage msgRGB(CHILD_ID_RGB, V_RGB);
MyMessage msgBrightness(CHILD_ID_BRIGHTNESS, V_PERCENTAGE);
MyMessage msgTemp(CHILD_ID_TEMP, V_TEMP);
MyMessage msgHum(CHILD_ID_HUM, V_HUM);
MyMessage msgLumMax(CHILD_ID_LUM_MAX, V_PERCENTAGE);
MyMessage msgTempoIteration(CHILD_ID_TEMPO_ITERATION, V_VAR1);
MyMessage msgNbIteration(CHILD_ID_NB_ITERATION, V_VAR1);

/* Prototype des fonctions */
void turnOff();
void set_rgb(uint32_t color, int l);
uint32_t Wheel(byte WheelPos);

void presentation()
{
	// Send the sketch version information to the gateway and Controller
	sendSketchInfo("MySensors_Veilleuse", "1.3");
	// Register all sensors to mySensors (they will be created as child devices)
	present(CHILD_ID_MODE, S_CUSTOM);
	present(CHILD_ID_RGB, S_RGB_LIGHT);
	present(CHILD_ID_BRIGHTNESS, S_DIMMER);
	present(CHILD_ID_TEMP, S_TEMP);
	present(CHILD_ID_HUM, S_HUM);
	present(CHILD_ID_LUM_MAX, S_CUSTOM);
	present(CHILD_ID_TEMPO_ITERATION, S_CUSTOM);
	present(CHILD_ID_NB_ITERATION, S_CUSTOM);
}

void setup()
{
	Serial.begin(115200);
	TH02.begin();
	strip.begin();
	strip.show();

	EEPROM.get(CHILD_ID_RGB, COLOR);
	EEPROM.get(CHILD_ID_BRIGHTNESS, BRIGHTNESS);
	EEPROM.put(CHILD_ID_LUM_MAX, LUM_MAX);
	EEPROM.get(CHILD_ID_MODE, MODE);
	EEPROM.put(CHILD_ID_TEMPO_ITERATION, TEMPO_ITERATION);
	EEPROM.put(CHILD_ID_NB_ITERATION, NB_ITERATION);

	MODE_CHANGE = 1;
}

// The loop function is called in an endless loop
void loop()
{
	boolean needRefresh = (millis() - lastRefreshTime) > SLEEP_TIME;
	if (needRefresh)
	{
		lastRefreshTime = millis();
		float Temperature = TH02.ReadTemperature();
		if (isnan(Temperature))
		{
			Serial.println("Failed reading temperature from sensor");
		}
		else if (Temperature != lastTemp)
		{
			lastTemp = Temperature;
			send(msgTemp.set(Temperature, 1));
		}
		float Humidity = TH02.ReadHumidity();
		if (isnan(Humidity))
		{
			Serial.println("Failed reading humidity from sensor");
		}
		else if (Humidity != lastHum)
		{
			lastHum = Humidity;
			send(msgHum.set(Humidity, 1));
		}
	}
	if ((MODE == 0) & (MODE_CHANGE == 1))
	{
		// Mode Off
		turnOff();
		MODE_CHANGE = 0;
	}
	else if ((MODE == 1) && ((MODE_CHANGE == 1) || (RGB_CHANGE == 1)) && (BRIGHTNESS != 0))
	{
		// Mode On
		set_rgb(COLOR, BRIGHTNESS);
		MODE_CHANGE = 0;
		RGB_CHANGE = 0;
	}
	else if ((MODE == 2))
	{
		// A reprendre le code pour pouvoir arréter le cycle instantanément (estion des délais)
		// Mode Rainbow Cycle
		if (MODE_CHANGE == 1)
		{
			MODE_CHANGE = 0;
			lastRainbowRefreshTime = millis();
		}
		boolean needRainbowRefresh = (millis() - lastRainbowRefreshTime) > (TEMPO_ITERATION);
		if (needRainbowRefresh)
		{
			uint16_t i, j;
			for (j = 0; j < 256 * 5; j++)
			{ // 5 cycles of all colors on wheel
				for (i = 0; i < strip.numPixels(); i++)
				{
					strip.setPixelColor(i, Wheel(((i * 256 / strip.numPixels()) + j) & 255));
				}
				strip.show();
			}
			lastRainbowRefreshTime = millis();
		}
	}
	else if ((MODE == 4))
	{
		// Mode réveil lumineux
		if (MODE_CHANGE == 1)
		{
			ALARM_ITERATION = 0;
			indent = BRIGHTNESS;
			lastAlarmRefreshTime = millis();
			MODE_CHANGE = 0;
		}
		boolean needAlarmRefresh = (millis() - lastAlarmRefreshTime) > (TEMPO_ITERATION * 1000);
		if (needAlarmRefresh)
		{
			if (ALARM_ITERATION < NB_ITERATION)
			{
				ALARM_ITERATION++;
				indent = BRIGHTNESS + (ALARM_ITERATION * floor((LUM_MAX - BRIGHTNESS) / NB_ITERATION));
				set_rgb(COLOR, indent);
				lastAlarmRefreshTime = millis();
			}
		}
	}
}

void receive(const MyMessage &message)
{
	int Type = message.type;
	int val = atoi(message.data);
	if (Type == V_RGB)
	{
		COLOR = val;
		RGB_CHANGE = 1;
		send(msgRGB.set(COLOR));
		EEPROM.put(CHILD_ID_RGB, COLOR);
	}
	else if (Type == V_PERCENTAGE)
	{
		if (message.sensor == CHILD_ID_BRIGHTNESS)
		{
			BRIGHTNESS = map(val, 0, 100, 0, 255);
			RGB_CHANGE = 1;
			send(msgBrightness.set(val));
			EEPROM.put(CHILD_ID_BRIGHTNESS, BRIGHTNESS);
		}
		if (message.sensor == CHILD_ID_LUM_MAX)
		{
			LUM_MAX = map(val, 0, 100, 0, 255);
			send(msgLumMax.set(val));
			EEPROM.put(CHILD_ID_LUM_MAX, LUM_MAX);
		}
	}
	else if (Type == V_VAR1)
	{
		if (message.sensor == CHILD_ID_MODE)
		{
			MODE = val;
			MODE_CHANGE = 1;
			send(msgMode.set(MODE));
			EEPROM.put(CHILD_ID_MODE, MODE);
		}
		else if (message.sensor == CHILD_ID_TEMPO_ITERATION)
		{
			TEMPO_ITERATION = val;
			send(msgTempoIteration.set(val));
			EEPROM.put(CHILD_ID_TEMPO_ITERATION, TEMPO_ITERATION);
		}
		else if (message.sensor == CHILD_ID_NB_ITERATION)
		{
			NB_ITERATION = val;
			send(msgNbIteration.set(val));
			EEPROM.put(CHILD_ID_NB_ITERATION, NB_ITERATION);
		}
	}
}

void turnOff()
{
	for (int i = 0; i < NUMBER_OF_LEDS; i++)
	{
		strip.clear();
	}
	strip.show();
}

void set_rgb(uint32_t color, int l)
{
	strip.setBrightness(l);
	for (int i = 0; i < NUMBER_OF_LEDS; i++)
	{
		strip.setPixelColor(i, color);
	}
	strip.show();
}

// Input a value 0 to 255 to get a color value.
// The colours are a transition r - g - b - back to r.
uint32_t Wheel(byte WheelPos)
{
	WheelPos = 255 - WheelPos;
	if (WheelPos < 85)
	{
		return strip.Color(255 - WheelPos * 3, 0, WheelPos * 3);
	}
	if (WheelPos < 170)
	{
		WheelPos -= 85;
		return strip.Color(0, WheelPos * 3, 255 - WheelPos * 3);
	}
	WheelPos -= 170;
	return strip.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}
