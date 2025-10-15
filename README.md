#  Path Retracing Robot (To-and-Fro Motion)

### FDP Course Project — Foundations of Design Practicum

An autonomous robot that records its motion path and retraces it on command using **ESP8266 (NodeMCU)** and **L298N motor driver**.  
The project implements a **stack-based motion tracking algorithm** in C++ to reverse and retrace previously executed motion commands.

---

##  Project Overview

The robot moves forward, backward, left, and right based on pre-defined or user-input commands.  
Each movement command is stored on a **stack** during the forward motion phase.  
When the **“Retrace”** command is issued, the robot pops commands from the stack and executes the reverse sequence, effectively retracing its path.

---

##  Hardware Components

| Component | Description |
|------------|-------------|
| **ESP8266 (NodeMCU)** | Microcontroller used for processing and Wi-Fi communication |
| **L298N Motor Driver** | Controls the direction and speed of DC motors |
| **DC Motors (x2)** | Provide bidirectional movement |
| **Chassis & Wheels** | Mechanical body and support structure |
| **Power Supply (12V)** | Drives motors and board |

---

##  Tech Stack

- **Programming Language:** C++ (Arduino framework)  
- **IDE:** Arduino IDE  
- **Microcontroller:** ESP8266 (NodeMCU)  
- **Algorithm Used:** Stack-based command storage and retracing logic  

---

##  Working Principle

1. The robot receives movement commands (`FORWARD`, `BACKWARD`, `LEFT`, `RIGHT`).
2. Each command is **pushed** onto a stack as it is executed.
3. When the **RETRACE** button/command is triggered:
   - The program **pops** each command from the stack.
   - Executes the **reverse** of that command (e.g., forward → backward).
4. The robot thus follows its **original path in reverse order**.



