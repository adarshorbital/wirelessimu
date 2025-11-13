import asyncio
from bleak import BleakClient, BleakScanner
import struct
import csv
import time
# using arduino_initialize_nano33 arduino code for when the IDE has to be open 
# using arduino_initialize_nano33_wireless arduino code for when IDE can be closed
SERVICE_UUID = "19B10000-E8F2-537E-4F6C-D104768A1214"
CHAR_UUID = "19B10001-E8F2-537E-4F6C-D104768A1214"

PACK_FMT = "<Iffffff"  # uint32 + 6 floats
PACK_SIZE = struct.calcsize(PACK_FMT)

CSV_FILE = "imu_data.csv"

async def main():
    print("Scanning for Nano33BLE...")
    devices = await BleakScanner.discover(timeout=10.0)
    
    target = None
    for d in devices:
        if d.name and "Nano33BLE" in d.name:
            target = d
            print(f"Found device: {d.name} at {d.address}")
            break
    
    if not target:
        print("ERROR: Device not found!")
        print("Make sure:")
        print("  1. Nano is powered and running the sketch")
        print("  2. PC Bluetooth is ON")
        print("  3. Serial Monitor shows 'BLE advertising'")
        return
    
    print(f"Connecting to {target.address}...")
    
    async with BleakClient(target.address, timeout=15.0) as client:
        print("Connected!")
        print(f"Logging data to {CSV_FILE}...")
        print("Press Ctrl+C to stop\n")
        
        with open(CSV_FILE, "w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(["pc_time", "nano_time_ms", "ax", "ay", "az", "gx", "gy", "gz"])
            
            def handle_notification(sender, data):
                if len(data) == PACK_SIZE:
                    timestamp_ms, ax, ay, az, gx, gy, gz = struct.unpack(PACK_FMT, data)
                    pc_time = time.time()
                    writer.writerow([pc_time, timestamp_ms, ax, ay, az, gx, gy, gz])
                    print(f"Time: {timestamp_ms:8d} ms | Accel: ({ax:6.2f}, {ay:6.2f}, {az:6.2f}) | Gyro: ({gx:7.2f}, {gy:7.2f}, {gz:7.2f})")
            
            await client.start_notify(CHAR_UUID, handle_notification)
            
            try:
                while True:
                    await asyncio.sleep(1)
            except KeyboardInterrupt:
                print("\nStopping...")
            
            await client.stop_notify(CHAR_UUID)
    
    print(f"Data saved to {CSV_FILE}")

if __name__ == "__main__":
    asyncio.run(main())