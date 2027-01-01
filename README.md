# scara_robot
Here, we explore the construction of a SCARA robot that, using machine vision and manual or voice commands, positions itself on a specific colored card.

<img width="1280" height="752" alt="photo_2027-01-01_01-37-00" src="https://github.com/user-attachments/assets/c9d5456e-4595-47e3-93be-628b78b6aaeb" />


# Requirements :  
1- ESP32   
2- Module ULN2003  
3- Stepper motor 24BYJ-48  
4- breadboard jumper wires (10 cm to 20 cm)  
5- Passive Buzzer  
6- Micro USB cable (connecting the controller to a computer)  


# ESP32 Pin Connections  
ESP32 GPIO	Connected Component	Description  
GPIO 14	Buzzer	Buzzer Signal  
GPIO 16	ULN2003 – IN1	Stepper Motor 1  
GPIO 17	ULN2003 – IN2	Stepper Motor 1  
GPIO 18	ULN2003 – IN3	Stepper Motor 1  
GPIO 19	ULN2003 – IN4	Stepper Motor 1  
GPIO 21	ULN2003 – IN1	Stepper Motor 2  
GPIO 22	ULN2003 – IN2	Stepper Motor 2  
GPIO 23	ULN2003 – IN3	Stepper Motor 2  
GPIO 27	ULN2003 – IN4	Stepper Motor 2  
## Power Connections
ESP32 / Power Supply	Connected Component  
5V External Power Supply	ULN2003 VCC (Motor 1)  
5V External Power Supply	ULN2003 VCC (Motor 2)  
GND	ULN2003 GND (Motor 1)  
GND	ULN2003 GND (Motor 2)  
ESP32 GND	Common GND  
3.3V / GPIO logic	Buzzer module (according to its specifications)  
### Communication  
- Wi-Fi: Wireless communication between ESP32 and the control application.  
- HTTP Server: Port 80.  
- POST /api/move: Motor movement commands.  
- GET /api/status: System status.  
# Construction Tips
For the first arm, since it needs to support a greater load without bending, it is best to use aluminum two sheets should be layered together to achieve the necessary strength. Ideally, the connection point between the first arm and the first motor should be located somewhere between the middle and the end of the arm to avoid placing excessive strain on the motor. Additionally, a plastic washer must be used when attaching the first arm to the first motor to ensure a secure connection.
For the second arm (the pointer), a plastic arm is sufficient.  
# WiFiConnection
Your mobile phone and the robot must be connected to the same Wi-Fi network.  
Then, assign values ​​to the following parameters in the code before uploading.  
const char* WIFI_SSID     = "";  
const char* WIFI_PASSWORD = "";  

// Static IP configuration  
// Fill all values before using static IP.  

const char* STATIC_IP    = "";  
const char* GATEWAY_IP   = "";  
const char* SUBNET_MASK  = "";  
const char* DNS_IP       = "";  
# Markers for arm detection  

## Code 0  

<img width="475" height="445" alt="0" src="https://github.com/user-attachments/assets/8b35dfba-3d85-44c6-8cd4-f8c520e4ead8" />  

## Code 1  

<img width="505" height="462" alt="1" src="https://github.com/user-attachments/assets/5fc83dcf-b61f-4e2a-80be-9a9d4217455b" />  

## Code 2  

<img width="477" height="455" alt="2" src="https://github.com/user-attachments/assets/049bfa7a-2b8d-4258-a798-c26e2276903e" />  

## sample 

<img width="514" height="555" alt="image" src="https://github.com/user-attachments/assets/e44d580b-852b-47d3-b6e8-face3f48400a" />  

<img width="576" height="1280" alt="photo_2027-01-01_03-31-35" src="https://github.com/user-attachments/assets/d40f0aea-2ec5-4922-b344-fda430e7c5b8" />  








