#include <ArduinoBLE.h>
#include <Arduino_BMI270_BMM150.h>

// Custom UUIDs for service and characteristic
BLEService imuService("19B10000-E8F2-537E-4F6C-D104768A1214");
BLECharacteristic imuChar("19B10001-E8F2-537E-4F6C-D104768A1214", BLERead | BLENotify, 28);

typedef struct __attribute__((packed)) {
  uint32_t timestamp_ms;
  float ax, ay, az;
  float gx, gy, gz;
} ImuPacket;

ImuPacket packet;
unsigned long lastSend = 0;
const unsigned long sendInterval = 20; // 50 Hz (1000ms / 50 = 20ms)

void setup() {
  Serial.begin(115200);
  // Removed the while (!Serial); line so it starts immediately
  
  delay(1000); // Short delay to let things stabilize
  
  if (!IMU.begin()) {
    // IMU failed, but we continue anyway (you won't know unless connected to Serial)
    while (1); // Halt here - you can remove this line if you want it to try BLE anyway
  }

  if (!BLE.begin()) {
    // BLE failed
    while (1); // Halt here
  }

  BLE.setLocalName("Nano33BLE");
  BLE.setDeviceName("Nano33BLE");
  BLE.setAdvertisedService(imuService);
  
  imuService.addCharacteristic(imuChar);
  BLE.addService(imuService);
  
  memset(&packet, 0, sizeof(packet));
  imuChar.writeValue((uint8_t*)&packet, sizeof(packet));
  
  BLE.advertise();
  
  // These Serial prints will work if USB is connected, but won't block if it's not
  Serial.println("BLE advertising as 'Nano33BLE'");
  Serial.println("Waiting for connection...");
}

void loop() {
  BLEDevice central = BLE.central();
  
  if (central) {
    Serial.print("Connected to: ");
    Serial.println(central.address());
    
    while (central.connected()) {
      unsigned long now = millis();
      
      if (now - lastSend >= sendInterval) {
        lastSend = now;
        
        float ax, ay, az, gx, gy, gz;
        
        if (IMU.accelerationAvailable()) {
          IMU.readAcceleration(ax, ay, az);
        }
        if (IMU.gyroscopeAvailable()) {
          IMU.readGyroscope(gx, gy, gz);
        }
        
        packet.timestamp_ms = now;
        packet.ax = ax;
        packet.ay = ay;
        packet.az = az;
        packet.gx = gx;
        packet.gy = gy;
        packet.gz = gz;
        
        imuChar.writeValue((uint8_t*)&packet, sizeof(packet));
      }
    }
    
    Serial.println("Disconnected");
  }
}