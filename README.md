# Autonomous-mobile-sentinel    
<table>
  <tr>
    <td align="center" width="33%">
      <img src="media/SKID%20STEER.gif"
           alt="Skid Steering Demonstration"
           width="70%">
      <br><b>Skid Steering</b>
    </td>
    <td align="center" width="33%">
      <img src="media/Midas%20small%20%2B%20yolo%20V8.png"
           alt="YOLOv8 + MiDaS Small"
           width="70%">
      <br><b>YOLOv8 + MiDaS Small | TensorRT FP16</b>
    </td>
 <td align="center" width="33%">
  <img src="https://raw.githubusercontent.com/Vikumar-labs/Autonomous-mobile-sentinel-Edge-ai-powered-industrial-safety-intelligence-robot/main/Prototype%20Images/Charging.jpg"
       alt="Autonomous Mobile Sentinel Charging"
       width="70%">
  <br><b>Robot Charging Setup</b>
</td>
  </tr>
</table>


AI-Powered Autonomous Mobile Industrial Surveillance and Safety-Assist Platform 

**Project Status:** Under Active Development

**Development Approach:** Designed and developed the mobile robot platform from the ground up, covering chassis design and fabrication, component selection, electronics integration and system development. 
# Autonomous Mobile Sentinel

### AI-Powered Autonomous Mobile Industrial Surveillance and Safety-Assist Platform

**Project Status:** Under Active Development

## Project Resources

▶️ [**Click to View Development Demos & Testing Videos**](https://drive.google.com/drive/folders/1V4Dyj1qGIu1_eIQu8fZqex-B0gkFiKzp) 

🏗️ [**Click to View System Architecture & Layered Robot Architecture**](https://github.com/Vikumar-labs/Autonomous-mobile-sentinel-Edge-ai-powered-industrial-safety-intelligence-robot/tree/main/doc)       

🔧 [**Click to View Hardware Design, Fabrication & Assembly Process**](https://github.com/Vikumar-labs/Autonomous-mobile-sentinel-Edge-ai-powered-industrial-safety-intelligence-robot/tree/main/Prototype%20Images)

🖼️ [**Click to View Physical Hardware Layout & Component Labelling**](https://github.com/Vikumar-labs/Autonomous-mobile-sentinel-Edge-ai-powered-industrial-safety-intelligence-robot/blob/main/doc/Multi-View%20Hardware%20Layout%20and%20Component%20Identification.png)

🧠 [**Click to View YOLOv8 + MiDaS Small – TensorRT FP16 Demo**](https://drive.google.com/drive/folders/1V4Dyj1qGIu1_eIQu8fZqex-B0gkFiKzp)

## Problem Statement

Industrial environments such as manufacturing plants, warehouses and heavy-equipment facilities involve continuous machinery operation, restricted work zones and dynamic human activity. These conditions create safety risks that require continuous monitoring and timely intervention.

Conventional fixed surveillance cameras provide visibility only within their installed fields of view, while manual safety supervision can make it difficult to maintain consistent coverage across large or changing industrial areas. Potential hazards, unsafe proximity to machinery and restricted-zone violations may therefore go unnoticed until they require immediate attention.

There is a need for a mobile, intelligent safety-monitoring platform capable of moving through designated industrial sectors, observing changing conditions, identifying potential hazards and delivering timely alerts.

<strong>The Autonomous Mobile Sentinel is being developed to address this need through mobile robotic patrol, <span style="color:#268BFF;">edge-AI-based perception, sensor integration and proactive industrial safety intelligence.</span></strong>

## Overview

The **Autonomous Mobile Sentinel** is an AI-powered mobile robotic platform being developed for industrial surveillance, hazardous-area monitoring and proactive safety assistance.

The robot is designed to patrol predefined industrial sectors, monitor environmental and operational conditions, identify potential safety risks and provide timely alerts.

It follows a sector-based monitoring approach, focusing on hazardous conditions and zone violations rather than continuous individual tracking.

The platform uses edge computing to process perception and safety-related information locally, with the objective of supporting responsive operation in industrial environments.

## Project Objectives

Develop a mobile robotic platform for autonomous patrol across predefined industrial sectors.

Implement vision-based human detection and safety-condition monitoring.

Identify potential hazards, unsafe proximity to machinery and restricted-zone violations.

Integrate environmental and motion sensors for multi-parameter industrial monitoring.

Provide audio-based voice announcements for safety alerts and hazard notifications.

Develop edge-AI-based perception and decision-making using the NVIDIA Jetson Orin Nano.

Implement LSTM-based temporal pattern analysis to study sequences of safety events, identify recurring risk patterns and support proactive hazard prediction.

## System Architecture

The platform is designed around two primary computing units, with UART providing communication between the high-level processing unit and the low-level controller.

| Subsystem | Hardware / Interface | Responsibility |
|---|---|---|
| Edge AI and high-level processing | NVIDIA Jetson Orin Nano (8GB) | Vision processing, perception and higher-level intelligence |
| Low-level control | ESP32 | Motor control, sensor interfacing and hardware communication |
| Inter-processor communication | UART Serial Communication | Exchange of motion commands and control data between Jetson Orin Nano and ESP32 |
| Locomotion | DC gear motors and BTS7960 drivers | Four-wheel skid-steer movement |
| Perception | Camera system | Visual monitoring and computer vision |
| Proximity sensing | HC-SR04 ultrasonic sensors | Obstacle-distance measurement |
| Motion sensing | MPU6050 | Accelerometer and gyroscope measurements |
| Audio alerts | MAX98357A and speaker | Audio output and voice announcements |
| Environmental monitoring | Sharp GP2Y1010AU0F and DS18B20 | Planned dust and temperature monitoring |

### Inter-Processor Communication

The NVIDIA Jetson Orin Nano communicates with the ESP32 through a **UART serial interface**. The Jetson handles high-level processing and sends motion commands to the ESP32, while the ESP32 manages low-level motor control and hardware interfacing.

*Environmental sensors and Jetson/camera mounting are planned hardware integrations, not completed installations.*




*Multi-view representation of the current prototype, including top, side and front views. Components marked as installation pending are planned additions.*

## Development Progress

| Development area | Current status |
|---|---|
| Four-wheel robot hardware | Prototype assembled |
| Motor control | Implemented and tested |
| Closed-loop locomotion | Completed milestone |
| Jetson–ESP32 integration | Further development and validation |
| Camera and edge-AI integration | Development stage |
| Obstacle detection | Planned integration and validation |
| Environmental monitoring | Sensor installation pending |
| Autonomous sector patrol | Planned development |
| Safety-event intelligence | Planned development |
| Voice alert system | Hardware identified; integration to be documented |

*Development statuses will be updated as implementation and testing progress.*

## Technology Stack

**Hardware**
- NVIDIA Jetson Orin Nano 8GB
- ESP32
- BTS7960 motor drivers
- DC metal gear motors
- HC-SR04 ultrasonic sensors
- MPU6050
- MAX98357A audio amplifier

**Software and Development**
- Python
- C++ / Arduino
- ROS 2
- OpenCV
- YOLO-based computer vision
- TensorRT
- Linux / Ubuntu

## Engineering Documentation

Technical documentation, hardware configuration, architecture diagrams, development notes and test records will be maintained in the `docs/` directory.

## Project Vision

The long-term objective is to develop a modular, edge-AI-powered industrial safety platform capable of autonomous sector patrol, real-time hazard awareness and proactive safety assistance.

The system is being developed incrementally, with emphasis on hardware reliability, perception accuracy, controlled mobility and practical industrial applicability.

---

**Autonomous Mobile Sentinel**  
*Engineering Development Project — Work in Progress*
