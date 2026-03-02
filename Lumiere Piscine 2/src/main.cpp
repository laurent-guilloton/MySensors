/**
 * MySensors_SwimmingPool_Device_1
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.1 - 2020-06-25: Création du sketch initial
 *
 * DESCRIPTION
 *
 * Sketch gérant le pilotage d'un ensemble de lampe via relais et d'un boutons poussoir avec un lien NRF24L01 Mysensors v2.0
 *
 * For more information, please visit:
 *
 */



// Enable debug prints
#define MY_DEBUG

// Enable and select radio type attached
#define MY_RADIO_RF24

// Define the NRF24 Channel
#define MY_RF24_CHANNEL (76)

// ID du noeud
#define MY_NODE_ID 114

// Enabled repeater feature for this node
#define MY_REPEATER_FEATURE

#include <Wire.h>
#include <SPI.h>
#include "SHT31.h"
#include <MySensors.h>

#define PIN_RELAY  3  // Arduino Digital I/O pin number for first relay (second on pin+1 etc)
#define RELAY_ON 1  // GPIO value to write to turn on attached relay
#define RELAY_OFF 0 // GPIO value to write to turn off attached relay

/* Bloc de création des Id et message Mysensors */
// ID des capteurs sur le noeud
#define CHILD_ID_STATE 1
#define CHILD_ID_TEMP 2
#define CHILD_ID_HUM 3

// Message MySensors
MyMessage stateMsg(CHILD_ID_STATE, V_STATUS);
MyMessage tempMsg(CHILD_ID_TEMP,V_TEMP);
MyMessage humMsg(CHILD_ID_HUM,V_HUM);

SHT31 sht31 = SHT31();

// initialisation des constantes
unsigned long SLEEP_TIME = 60000; // Sleep time between reads (in milliseconds)
unsigned long lastRefreshTime = 0; // Use this to implement a non-blocking delay function

float Temperature=0;
float Humidity=0;

float lastTemp=0;
float lastHum=0;

void presentation()
{
  // Send the sketch version information to the gateway
  sendSketchInfo("MySensors_Node_SP_2", "1.0");

  // Register all sensors to gw (they will be created as child devices)
  present(CHILD_ID_STATE, S_BINARY);
  present(CHILD_ID_TEMP, S_TEMP);
  present(CHILD_ID_HUM, S_HUM);
}

void setup()
{
	  Serial.begin(115200);
	  sht31.begin();  
	  pinMode(PIN_RELAY, OUTPUT);
	  // Set relay to last known state (using eeprom storage)
	  digitalWrite(PIN_RELAY, loadState(CHILD_ID_STATE));
	  send(stateMsg.set(loadState(CHILD_ID_STATE)));
	 // Serial.print("Etat initial du relais : ");
	 // Serial.println(loadState(CHILD_ID_STATE));
 }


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
			send(tempMsg.set(Temperature, 1));
		}
		Humidity = sht31.getHumidity();
		if (isnan(Humidity)) {
			Serial.println("Failed reading humidity from sensor");
		} else if (Humidity != lastHum) {
			lastHum = Humidity;
			send(humMsg.set(Humidity, 1));
		}
	}

}

void receive(const MyMessage &message)
{
	// We only expect one type of message from controller. But we better check anyway.
	if (message.type==V_STATUS) {
		if (message.sensor==CHILD_ID_STATE)
		{
			// Change relay state
			bool state = message.getBool();
			digitalWrite(PIN_RELAY, state);
			send(stateMsg.set(state));
			// Store state in eeprom
			saveState(CHILD_ID_STATE, state);
		//	Serial.print("Etat du relais : ");
		//	Serial.println(loadState(CHILD_ID_STATE));
		}
	}
}
