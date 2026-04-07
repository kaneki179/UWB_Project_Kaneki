/*
 * ANCRE 1 — Portenta C33 + UWB Shield
 * MAC : {0xA1, 0x01}
 * Range avec : Tag1 {0x51,0x01} et Tag2 {0x51,0x02}
 */
#include <PortentaUWBShield.h>

#define ANCHOR_ID 1

// MACs
uint8_t anchorMac[] = {0xA1, 0x01};
uint8_t tag1Mac[]   = {0x51, 0x01};
uint8_t tag2Mac[]   = {0x51, 0x02};

void rangingHandler(UWBRangingData &rangingData) {
  if (rangingData.measureType() == (uint8_t)uwb::MeasurementType::TWO_WAY) {
    RangingMeasures twr = rangingData.twoWayRangingMeasure();
    for (int j = 0; j < rangingData.available(); j++) {
      if (twr[j].status == 0 && twr[j].distance != 0xFFFF) {
        // Format : A:1,T:XX,D:YYY
        // (lisible par le script Python)
        Serial.print("A:");  Serial.print(ANCHOR_ID);
        Serial.print(",T:"); Serial.print(twr[j].peer_addr[1], HEX);
        Serial.print(",D:"); Serial.print(twr[j].distance);
        Serial.println(" cm");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== ANCRE 1 — {0xA1,0x01} ===");

  pinMode(LEDR, OUTPUT);
  digitalWrite(LEDR, HIGH);

  UWB.registerRangingCallback(rangingHandler);
  UWB.begin();
  Serial.print("[UWB] Init");
  while (UWB.state() != 0) { delay(100); Serial.print("."); }
  Serial.println(" OK");

  UWBMacAddress srcAddr(UWBMacAddress::Size::SHORT, anchorMac);

  // Session avec Tag 1 — sessionID=0xA1010001, preamble=9
  UWBMacAddress dst1(UWBMacAddress::Size::SHORT, tag1Mac);
  UWBMultiSessionAnchor session1(0xA1010001, srcAddr, dst1, 9);
  UWBSessionManager.addSession(session1);
  session1.init();
  session1.start();

  // Session avec Tag 2 — sessionID=0xA1010002, preamble=10
  UWBMacAddress dst2(UWBMacAddress::Size::SHORT, tag2Mac);
  UWBMultiSessionAnchor session2(0xA1010002, srcAddr, dst2, 10);
  UWBSessionManager.addSession(session2);
  session2.init();
  session2.start();

  Serial.println("[OK] Ancre 1 prête — 2 sessions actives");
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last > 3000) {
    last = millis();
    Serial.println("[Ancre1] Active...");
  }
}