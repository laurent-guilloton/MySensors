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
#define MY_NODE_ID 103

// Enabled repeater feature for this node
#define MY_REPEATER_FEATURE

#include <MySensors.h>
#include <Bounce2.h>

#define PIN_RELAY  4  // Arduino Digital I/O pin number for  relay
#define PIN_BUTTON 3  // Arduino Digital I/O pin number for button
#define RELAY_ON 1  // GPIO value to write to turn on attached relay
#define RELAY_OFF 0 // GPIO value to write to turn off attached relay

/* Bloc de création des Id et message Mysensors */
// ID des capteurs sur le noeud
#define CHILD_ID_STATE 1
#define CHILD_ID_BUTTON 2

// Message MySensors
MyMessage stateMsg(CHILD_ID_STATE, V_STATUS);
MyMessage buttonMsg(CHILD_ID_BUTTON,V_TRIPPED);


Bounce debouncer = Bounce(); 
bool oldValue=0;


void presentation()  
{
  // Send the sketch version information to the gateway and Controller
  sendSketchInfo("MySensors_Node_SP_1", "1.0");

  // Register all sensors to gw (they will be created as child devices)
  present(CHILD_ID_STATE, S_BINARY);  
  present(CHILD_ID_BUTTON, S_LIGHT); 

}

void setup()  
{  
  // Setup the button
  pinMode(PIN_BUTTON,INPUT_PULLUP);
  digitalWrite(PIN_BUTTON,HIGH);

  // After setting up the button, setup debouncer
  debouncer.attach(PIN_BUTTON);
  debouncer.interval(200);



  // Make sure relays are off when starting up
  pinMode(PIN_RELAY, OUTPUT);   
  digitalWrite(PIN_RELAY, loadState(CHILD_ID_STATE));
}

/*
*  Example on how to asynchronously check for new messages from gw
*/
void loop() 
{
  debouncer.update();
  // Get the update value
  bool value = debouncer.read();
  
  if (value != oldValue)
  {
     // Send in the new value
   if (value==0)
   {
     send(buttonMsg.set(value==HIGH ? 1 : 0));
     saveState(CHILD_ID_BUTTON, value);
   }
    oldValue = value;
  }
} 

void receive(const MyMessage &message) {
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
		}
  }
}