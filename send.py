import serial
import time

arduino = None

# Start connection to Arduino and stop program if we can't
def startconnection():
    global arduino
    try:
        arduino = serial.Serial('COM3', 9600, timeout=1)
        time.sleep(2)
        return 1
    except serial.SerialException as e:
        print(f"Error connecting to Arduino: {e}")
        return 0


def send(xzangle, finalangle, extension):
    # Send the angles to the Arduino
    arduino.write(f"{xzangle},{finalangle},{extension}".encode())
    print(f"Sent angles: {xzangle}, {finalangle}, {extension}")
    while True:
        line = arduino.readline().decode().rstrip()
        print(line)
        if line == "Done":
            return 0


# Tell the Arduino to save its positions to EEPROM, then close the port
def closeconnection():
    global arduino
    arduino.write(b"STOP")
    time.sleep(3) #Give the arduino time to save.
    arduino.close()

if __name__ == "__main__":
    # Test
    xzangle = 0.0  # Replace with your calculated xz angle
    finalangle = 0.0  # Replace with your calculated final angle
    extension = 0.0  # Replace with your calculated extension
    startconnection()
    send(xzangle, finalangle, extension)
    closeconnection()
