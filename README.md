# CHETAK – An Intelligent Wearable System for Student Safety and Emergency Response

<p align="center">
  <strong>Detect • Identify • Locate • Alert • Respond</strong><br>
  A wearable student-safety concept that aims to connect students with timely help during emergencies.
</p>

<p align="center">
  <a href="https://chetak-sandy.vercel.app/"><strong>🌐 View Live Demo</strong></a>
  &nbsp;•&nbsp;
  <a href="https://github.com/Gourishi/chetak"><strong>💻 GitHub Repository</strong></a>
</p>

---

## About CHETAK

CHETAK is our attempt to make a student ID card more useful than a means of identification. We are developing an intelligent wearable system that can help students seek assistance when they face an emergency or feel unsafe on campus.

Students may experience situations such as bullying, harassment, accidents, or medical emergencies where asking for help and sharing their location can be difficult. CHETAK aims to make this process easier by bringing together embedded electronics, GPS, sensors, and wireless communication in a compact wearable form.

The proposed system includes an SOS button, an incident-reporting button, location tracking, a display, camera capability, and sensor-based monitoring. When a student triggers an alert, the system is intended to collect relevant information and share it with an authorized response platform so that the concerned people can coordinate assistance.

Our approach follows five steps:

**Detect → Identify → Locate → Alert → Respond**

Our goal is to make emergency assistance more accessible and help create a safer, more responsive campus environment.

## Prototype Gallery

### Hardware prototype

The prototype assembly brings the controller, display, camera, GPS module, and user input components together on a single development board.

![CHETAK hardware prototype](assets/chetak-hardware-prototype.webp)

### Wearable enclosure

The enclosure demonstrates how the electronics can be arranged in a compact, ID-card-style wearable form, with access to the display, camera, buttons, and status indicators.

![CHETAK enclosure prototype](assets/chetak-enclosure-prototype.jpg)

## Key Features

- **SOS emergency activation:** A dedicated button to initiate an emergency alert.
- **Incident reporting:** A separate user input for reporting a safety concern.
- **GPS-based location:** Designed to obtain location information through a GPS module.
- **Sensor integration:** Supports motion and other sensor-based monitoring, depending on the final hardware configuration.
- **Camera capability:** ESP32-CAM module for potential visual verification and monitoring use cases.
- **On-device feedback:** OLED display, buzzer, and LED indicators for device status and alerts.
- **Expandable platform:** A modular design that can be extended with a monitoring dashboard and intelligent event analysis.

*The exact availability of each feature depends on firmware integration and testing. Features shown as planned or under development should not be treated as fully operational.*

## Hardware Components

The current prototype photographs visibly show an ESP32 development board, ESP32-CAM, OLED display, GPS module, push buttons, and additional sensor/electronic modules.

The wider project component plan includes:

| Component | Intended purpose |
|---|---|
| ESP32 DevKit | Main controller |
| ESP32-CAM | Camera functionality |
| NEO-6M GPS | Location tracking |
| SSD1306 OLED | Displaying device information |
| Push buttons | SOS and incident-report activation |
| Buzzer and LEDs | Audible and visual alerts |
| MPU6050 | Motion and orientation sensing |
| MAX30102 | Heart-rate and SpO₂-related sensor readings |
| DS18B20 | Temperature sensing |
| Li-Po battery and charging module | Portable power and charging |

*This table describes the project component plan; it does not imply that every listed module is installed or fully functional in the photographed prototype.*

## How CHETAK Is Intended to Work

1. **Detect:** A student activates the SOS/report button, or a configured sensor identifies a relevant event.
2. **Identify:** The alert is associated with the student's registered identity.
3. **Locate:** The GPS module obtains available location information.
4. **Alert:** The system sends the event information to the configured monitoring platform.
5. **Respond:** Authorized staff can use the received information to coordinate assistance.

## Technology

- **Embedded hardware:** ESP32 and ESP32-CAM
- **Programming:** C/C++ using the Arduino framework
- **Location:** NEO-6M GPS
- **Sensors:** MPU6050, MAX30102, DS18B20 (as supported by the final build)
- **Display:** SSD1306 OLED
- **Communication:** Wi-Fi, UART, I²C and serial communication
- **Web demo:** [CHETAK live demo](https://chetak-sandy.vercel.app/)

## Live Demo

Explore the deployed CHETAK website:

**https://chetak-sandy.vercel.app/**

The website demonstrates the project's digital interface. Hardware functionality and live device-to-dashboard communication should be evaluated separately according to the features currently integrated and tested.

## Getting Started

Clone the team's repository:

```bash
git clone https://github.com/Gourishi/chetak.git
cd chetak
```

Open the project in your preferred code editor. Follow the setup instructions in the relevant source-code folders. Hardware firmware may require the Arduino IDE, ESP32 board support, and the libraries specified by the code.

## Privacy and Safety

CHETAK is intended as an assistive campus-safety concept. Location and personal information should only be shared with authorized people and handled responsibly. Sensor readings are indicative only and are not a substitute for professional medical equipment or diagnosis.

CHETAK is not a replacement for emergency services or institutional security procedures. Any real-world deployment should be tested thoroughly and follow applicable privacy, safety, and institutional requirements.

## Current Development Stage

**Stage: Physical prototype and software demonstration**

The project has a physical hardware prototype and a deployed web demo. Further work includes validating each sensor, testing the SOS and incident-report flows end to end, confirming GPS performance, improving power management, and verifying communication between the wearable and the web platform.

## Future Scope

- Reliable real-time communication between the wearable and monitoring dashboard
- Role-based alerts for authorized faculty and campus security
- Improved event verification and alert prioritization
- AI-assisted analysis of validated sensor data
- Better battery life and a compact custom PCB
- Usability, privacy, and reliability testing in realistic campus scenarios

## Project Information

| Detail | Information |
|---|---|
| Project name | CHETAK |
| Official title | An Intelligent Wearable System for Student Safety and Emergency Response |
| Domain | IoT, Embedded Systems, AI and Student Safety |
| Theme | AI for Social Impact |
| GitHub repository | [Gourishi/chetak](https://github.com/Gourishi/chetak) |
| Live demo | [chetak-sandy.vercel.app](https://chetak-sandy.vercel.app/) |
| Development stage | Physical prototype and software demonstration |

## Team and Contributions

CHETAK is a team project. Visit the [GitHub repository](https://github.com/Gourishi/chetak) to view the source code and contributor information. Contributions, suggestions, and feedback are welcome.

---

<p align="center">
  <strong>CHETAK – Because every student deserves to feel safe.</strong><br>
  Building technology for a safer tomorrow.
</p>
