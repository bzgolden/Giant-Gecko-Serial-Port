import serial

ser = serial.Serial("/dev/ttyACM0", 115200) #no timeout since i want to stall at the readline
#replace /dev/ttyACM0 with COMn for windows
a = ''
while a != "exit":
    a = input("Input a starting string: ")
    ser.write(bytes(a, 'utf-8'))
    x = ser.readline()
    print(x)
