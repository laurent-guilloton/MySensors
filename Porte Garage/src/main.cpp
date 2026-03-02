/**
 * MySensors_Garage
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: GUILLOTON Laurent
 * Version 1.1 - 2020-10-19: Création du sketch initial
 *
 * DESCRIPTION
 *
 * Sketch gérant le pilotage d'un portail de garage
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
#define MY_NODE_ID 201

// Enabled repeater feature for this node
#define MY_REPEATER_FEATURE

#include <SPI.h>
#include <MySensors.h>

#define PIN_CONTACT 7 // Arduino Digital I/O pin number for first relay (second on pin+1 etc)
#define CONTACT_ON 1  // GPIO value to write to turn on attached relay
#define CONTACT_OFF 0 // GPIO value to write to turn off attached relay

/* Bloc de création des Id et message Mysensors */
// ID des capteurs sur le noeud
#define CHILD_ID_STATE 1

// Message MySensors
MyMessage stateMsg(CHILD_ID_STATE, V_STATUS);

// initialisation des constantes
unsigned long SLEEP_TIME = 60000;  // Sleep time between reads (in milliseconds)
unsigned long lastRefreshTime = 0; // Use this to implement a non-blocking delay function

void presentation()
{
	// Send the sketch version information to the gateway
	sendSketchInfo("MySensors_Garage", "1.0");

	// Register all sensors to gw (they will be created as child devices)
	present(CHILD_ID_STATE, S_BINARY);
}

void setup()
{
	Serial.begin(115200);
	pinMode(PIN_CONTACT, OUTPUT);
	// Set relay to last known state (using eeprom storage)
	digitalWrite(PIN_CONTACT, 0); // Au redémarrage du noeud, ont force la sortie a 0
	send(stateMsg.set(0));
}

void loop()
{
}

void receive(const MyMessage &message)
{
	// We only expect one type of message from controller. But we better check anyway.
	// Version avec appuie cycle d'1 seconde lors de l'appuie sur la commande
	if (message.type == V_STATUS)
	{
		if (message.sensor == CHILD_ID_STATE)
		{
			digitalWrite(PIN_CONTACT, 1);
			send(stateMsg.set(1));
			wait(1000);
			digitalWrite(PIN_CONTACT, 0);
			send(stateMsg.set(0));
		}
	}
}
