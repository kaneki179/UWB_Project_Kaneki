/*
 * STELLA TAG 2 — MAC {0x51, 0x02}
 * Répond aux 3 ancres
 */
#include "StellaUWB.h"

uint8_t tagMac[]    = {0x51, 0x02};  // Cette Stella
uint8_t anchor1[]   = {0xA1, 0x01};
uint8_t anchor2[]   = {0xA1, 0x02};
uint8_t anchor3[]   = {0xA1, 0x03};

void rangingHandler(UWBRangingData &rangingData) {
  if (rangingData.measureType() == (uint8_t)uwb::MeasurementType::TWO_WAY) {
    RangingMeasures twr = rangingData.twoWayRangingMeasure();
    for (int j = 0; j < rangingData.available(); j++) {
      if (twr[j].status == 0 && twr[j].distance != 0xFFFF) {
        Serial.print("[Tag2] Ancre 0x");
        Serial.print(twr[j].peer_addr[1], HEX);
        Serial.print(" -> ");
        Serial.print(twr[j].distance);
        Serial.println(" cm");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== STELLA TAG 2 — {0x51,0x02} ===");

  UWBMacAddress srcAddr(UWBMacAddress::Size::SHORT, tagMac);
  UWBMacAddress dst1(UWBMacAddress::Size::SHORT, anchor1);
  UWBMacAddress dst2(UWBMacAddress::Size::SHORT, anchor2);
  UWBMacAddress dst3(UWBMacAddress::Size::SHORT, anchor3);

  UWB.registerRangingCallback(rangingHandler);
  UWB.begin();
  Serial.print("[UWB] Init");
  while (UWB.state() != 0) { delay(100); Serial.print("."); }
  Serial.println(" OK");

  // Session avec Ancre1 — sessionID=0xA1010002, preamble=10
  UWBMultiSessionTag s1(0xA1010002, srcAddr, dst1, 10);
  UWBSessionManager.addSession(s1);
  s1.init(); s1.start();

  // Session avec Ancre2 — sessionID=0xA2020002, preamble=12
  UWBMultiSessionTag s2(0xA2020002, srcAddr, dst2, 12);
  UWBSessionManager.addSession(s2);
  s2.init(); s2.start();

  // Session avec Ancre3 — sessionID=0xA3030002, preamble=10
  UWBMultiSessionTag s3(0xA3030002, srcAddr, dst3, 10);
  UWBSessionManager.addSession(s3);
  s3.init(); s3.start();

  Serial.println("[OK] Tag2 prêt — 3 sessions actives");
}

void loop() { delay(1000); }