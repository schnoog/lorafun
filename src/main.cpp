#include "Arduino.h"

#define USEMYRADIO

// Turns the 'PRG' button into the power button, long press is off 
#define HELTEC_POWER_BUTTON   // must be before "#include <heltec_unofficial.h>"

// Uncomment this if you have Wireless Stick v3
#define HELTEC_WIRELESS_STICK

// creates 'radio', 'display' and 'button' instances 
#include <heltec_unofficial.h>



#ifdef USEMYRADIO
      #define PAUSE               0
      #define FREQUENCY           866.3
      // LoRa bandwidth. Keep the decimal point to designate float.
      // Allowed values are 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125.0, 250.0 and 500.0 kHz.
      #define BANDWIDTH           250.0
      // Number from 5 to 12. Higher means slower but higher "processor gain",
      // meaning (in nutshell) longer range and more robust against interference. 
      #define SPREADING_FACTOR    9

      // Transmit power in dBm. 0 dBm = 1 mW, enough for tabletop-testing. This value can be
      // set anywhere between -9 dBm (0.125 mW) to 22 dBm (158 mW). Note that the maximum ERP
      // (which is what your antenna maximally radiates) on the EU ISM band is 25 mW, and that
      // transmissting without an antenna can damage your hardware.
      // 14dBm for 25mW.
      #define TRANSMIT_POWER      0
      String rxdata;
      volatile bool rxFlag = false;
      long counter = 0;
      uint64_t last_tx = 0;
      uint64_t tx_time;
      uint64_t minimum_pause;

      void rx() {
        rxFlag = true;
      }


#endif

void setup() {
  heltec_setup(); 
  Serial.println("Serial works");
  // Display
  display.println("Display works ");
  // Radio

  int state = radio.begin();
  if (state == RADIOLIB_ERR_NONE) {
    display.println("Radio OK");
    
  } else {
    display.printf("radio fail, code: %i\n", state);
  }

#ifdef USEMYRADIO
  radio.setDio1Action(rx);
  // Set radio parameters
  both.printf("Frequency: %.2f MHz\n", FREQUENCY);
  RADIOLIB_OR_HALT(radio.setFrequency(FREQUENCY));
  both.printf("Bandwidth: %.1f kHz\n", BANDWIDTH);
  RADIOLIB_OR_HALT(radio.setBandwidth(BANDWIDTH));
  both.printf("Spreading Factor: %i\n", SPREADING_FACTOR);
  RADIOLIB_OR_HALT(radio.setSpreadingFactor(SPREADING_FACTOR));
  both.printf("TX power: %i dBm\n", TRANSMIT_POWER);
  RADIOLIB_OR_HALT(radio.setOutputPower(TRANSMIT_POWER));
  // Start receiving
  RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
#endif
  
  // Battery
  float vbat = heltec_vbat();
  display.printf("Vbat: %.2fV (%d%%)\n", vbat, heltec_battery_percent(vbat));
}


void loop() {
  heltec_loop();
  bool tx_legal = millis() > last_tx + minimum_pause;


#ifdef USEMYRADIO
    // Transmit when the button is pressed
    if (button.isSingleClick()) {
      // In case of button click, tell user to wait
      if (!tx_legal) {
        both.printf("Legal limit, wait %i sec.\n", (int)((minimum_pause - (millis() - last_tx)) / 1000) + 1);
        return;
      }
      both.printf("TX [%s] ", String(counter).c_str());
      radio.clearDio1Action();
      heltec_led(50); // 50% brightness is plenty for this LED
      tx_time = millis();
      RADIOLIB(radio.transmit(String(counter++).c_str()));
      tx_time = millis() - tx_time;
      heltec_led(0);
      if (_radiolib_status == RADIOLIB_ERR_NONE) {
        both.printf("OK (%i ms)\n", (int)tx_time);
      } else {
        both.printf("fail (%i)\n", _radiolib_status);
      }
      // Maximum 1% duty cycle
      minimum_pause = tx_time * 100;
      last_tx = millis();
      radio.setDio1Action(rx);
      RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
    }

    // If a packet was received, display it and the RSSI and SNR
    if (rxFlag) {
      rxFlag = false;
      radio.readData(rxdata);
      if (_radiolib_status == RADIOLIB_ERR_NONE) {
        both.printf("RX [%s]\n", rxdata.c_str());
        both.printf("  RSSI: %.2f dBm\n", radio.getRSSI());
        both.printf("  SNR: %.2f dB\n", radio.getSNR());
      }
      RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
    }  
#else
// Button
    if (button.isSingleClick()) {
      display.println("Button works");
      // LED
      for (int n = 0; n <= 20; n++) { heltec_led(n); delay(5); }
      for (int n = 20; n >= 0; n--) { heltec_led(n); delay(5); }
      display.println(heltec_temperature());
    }
#endif

}