# CHETAK – An Intelligent Wearable System for Student Safety and Emergency Response

\<p align="center">   \<strong>Detect • Identify • Locate • Alert • Respond\</strong> \</p>

\<p align="center">   A smart wearable ID card concept designed to strengthen student safety through emergency alerts, location tracking, and health-related monitoring. \</p>

---

## 🚀 About CHETAK

**CHETAK** is an intelligent wearable student ID card designed to make educational campuses safer and more responsive during emergencies.

Traditional student ID cards mainly serve identification purposes. CHETAK aims to take this a step further by integrating embedded systems, sensors, GPS technology, and wireless communication into a compact wearable device.

The system is designed to help students send emergency alerts, share their location, and provide useful health-related readings when assistance is needed.

Our vision is simple: **Turn an ordinary student ID card into a smart safety companion.**

## 🎯 Problem Statement

Students may face situations such as bullying, harassment, medical emergencies, accidents, or other safety threats on campus. In such situations, getting help quickly and communicating their location can be difficult.

CHETAK aims to address these challenges through an accessible, technology-driven emergency response system.

## 💡 Key Features

- **🆘 SOS Emergency Alert:** A dedicated button to initiate an emergency alert.
- **📍 GPS Location Tracking:** Uses GPS technology to obtain the student's location.
- **⚠️ Incident Reporting:** A separate button for reporting safety-related incidents.
- **❤️ Health-Related Monitoring:** Integrates sensors to collect selected physiological readings.
- **📷 Camera Integration:** ESP32-CAM for potential visual verification and monitoring applications.
- **📡 Wireless Communication:** ESP32-based connectivity for transmitting information.
- **🔔 Emergency Indicators:** Buzzer and LED indicators for alerts and device status.
- **📟 OLED Display:** Displays relevant device information and status.

*Feature availability depends on hardware integration, firmware development, and testing.*

## ⚙️ Hardware Components

| Component           | Purpose                                |
| ------------------- | -------------------------------------- |
| ESP32 DevKit V1     | Main microcontroller                   |
| ESP32-CAM           | Camera functionality                   |
| MPU6050             | Motion and orientation sensing         |
| MAX30102            | Heart-rate and SpO₂-related sensing    |
| DS18B20             | Temperature sensing                    |
| NEO-6M GPS          | Location tracking                      |
| SSD1306 OLED        | Information display                    |
| SOS Button          | Emergency alert activation             |
| Report Button       | Incident reporting                     |
| Active Buzzer       | Audible alerts                         |
| Red & Green LEDs    | Emergency and normal status indication |
| 3.7V Li-Po Battery  | Portable power supply                  |
| TP4056 USB-C Module | Battery charging                       |

## 🔄 How CHETAK Works

The proposed system follows a simple emergency response workflow:

1. **Detect:** Sensors and user inputs identify a possible emergency or safety concern.
2. **Identify:** The system is associated with the student's identification.
3. **Locate:** GPS obtains the available location information.
4. **Alert:** The emergency event can be communicated to the designated response system.
5. **Respond:** Authorized personnel can use the received information to coordinate assistance.

## 🧠 Technology Stack

- **Embedded Systems:** ESP32, ESP32-CAM
- **Programming:** C/C++ (Arduino framework)
- **Sensors:** MPU6050, MAX30102, DS18B20
- **Navigation:** NEO-6M GPS
- **Communication:** Wi-Fi and serial communication
- **Display:** SSD1306 OLED
- **Power Management:** Li-Po battery and TP4056 charging module

## 🏗️ System Architecture

```text
        STUDENT
           |
     CHETAK ID CARD
           |
   +-------+--------+
   |                |
SOS / Report     Sensors
   |                |
   +-------+--------+
           |
       ESP32 MCU
           |
   +-------+--------+
   |                |
 GPS Module     ESP32-CAM
   |                |
   +-------+--------+
           |
    Wireless Communication
           |
   Emergency Monitoring
           |
   Alert & Response System
```

## 🛠️ Getting Started

### Requirements

- ESP32 DevKit V1
- Required sensors and modules listed above
- USB data cable
- Arduino IDE
- Compatible libraries for the connected modules

### Basic Setup

1. Clone this repository:

   ```bash
   git clone https://github.com/YOUR-USERNAME/YOUR-REPOSITORY.git
   ```

2. Open the project folder.

3. Install the required ESP32 board support in Arduino IDE.

4. Install the libraries used by the firmware.

5. Connect the hardware according to the circuit diagram.

6. Configure the Wi-Fi credentials and other required settings in the firmware.

7. Select the correct ESP32 board and COM port.

8. Upload the code and test each module individually before full integration.

*Update the setup instructions and library list according to the final firmware in this repository.*

## 🔐 Privacy & Safety

CHETAK is designed with student privacy and responsible data handling in mind.

- Location information should only be accessed by authorized personnel.
- Health-related readings should be treated as indicative sensor measurements, not medical diagnoses.
- Student information must be protected from unauthorized access.
- Any real-world deployment should follow applicable institutional policies and data protection requirements.

**Important:** CHETAK is an assistive safety prototype, not a replacement for emergency services, professional medical equipment, or institutional security systems.

## 🌍 Social Impact

CHETAK aims to contribute towards:

- Safer and more responsive educational campuses.
- Faster communication during student emergencies.
- Improved access to location information when assistance is required.
- Greater awareness of student safety and well-being.
- Technology-driven emergency support.

## 📌 Current Development Status

**Project Stage:** Prototype Development

The project focuses on hardware integration, sensor testing, emergency input handling, GPS functionality, and the development of a reliable emergency response workflow.

Further development will focus on improving system reliability, power efficiency, communication, privacy, and overall device usability.

## 🔮 Future Scope

- Real-time emergency monitoring dashboard.
- Authorized parent, faculty, and campus security notifications.
- Improved incident verification.
- Cloud-based event and alert management.
- Compact PCB design and optimized wearable enclosure.
- Improved battery life and communication reliability.
- Intelligent event analysis to reduce false alerts.

## 🤝 Contributions

We welcome suggestions, ideas, and contributions that can improve CHETAK.

If you are interested in contributing:

1. Fork this repository.
2. Create a new branch.
3. Make your changes.
4. Submit a Pull Request with a clear explanation.

## 👨‍💻 Project Information

**Project Name:** CHETAK
**Official Title:** An Intelligent Wearable System for Student Safety and Emergency Response
**Domain:** AI, IoT, Embedded Systems & Student Safety
**Theme:** AI for Social Impact
**Platform:** ESP32-based Wearable System
**Development Stage:** Prototype Development

---

\<p align="center">
&#x20; \<strong>CHETAK – Because Every Student Deserves to Feel Safe.\</strong>
\</p>

\<p align="center">
&#x20; Building technology for a safer tomorrow. ❤️
\</p>
