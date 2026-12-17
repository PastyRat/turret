import send

if send.startconnection() == 0:
    exit()

send.arduino.write(b"END")  # Send the message to set all motors to 0
while send.arduino.readline().decode().rstrip() != "Done":
    pass

send.closeconnection()  # Save the zeroed positions to EEPROM and close
