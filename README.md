# Fault-Tolerant RTOS Design Patterns

## Project Overview
This project designs and evaluates a small RTOS-based fault-tolerant software prototype using the FreeRTOS Windows port/demo. The goal is to demonstrate how RTOS design patterns can be used to detect faults, recover from failures, and maintain correct system behavior in critical task execution.

Our implementation focuses on three core fault-tolerance mechanisms:

- watchdog-based fault detection and recovery
- task replication for critical functions
- majority voting to mask incorrect outputs

The project is intentionally scoped as a **software-based RTOS prototype** so that the system can be implemented, tested, measured, and clearly presented within the course project timeline.

---

## Selected Topic
**Fault-Tolerant RTOS Design Patterns**

**Description:**  
Implement watchdog-based recovery, task replication, and majority voting for critical functions. Measure recovery time and overhead of the fault-tolerance mechanisms.

**Research Questions:**
- What is an effective replication degree for this prototype?
- Can the system detect and recover from transient faults?
- What measurable overhead is introduced by monitoring, replication, and voting?

**Learning Outcomes:**  
LO2, LO3, LO5

---

## Project Goal
The goal of this project is to build a fault-tolerant RTOS prototype that is:

- technically correct
- feasible to implement in the course timeframe
- easy to demonstrate live in a presentation
- clearly connected to RTOS concepts taught in class

Rather than building a large or hardware-heavy system, we are focusing on a clean, explainable prototype that allows us to clearly show:

- normal RTOS task behavior
- fault injection
- fault detection
- recovery
- fault masking through majority voting
- measurable overhead and tradeoffs

This makes the project strong both technically and for presentation/demo purposes.

---

## Why This Project Is Feasible
This project is being developed as a **software-only prototype** using the **FreeRTOS Windows port/demo**. That makes the core project much more manageable while still letting us demonstrate real RTOS services and fault-tolerance mechanisms.

The following aspects are realistic and feasible for this project:

- multiple RTOS tasks with different priorities
- heartbeat-based task health monitoring
- detection of stalled or delayed tasks
- controlled transient fault injection
- replicated execution of a small critical task
- majority voting across replicas
- recovery through task restart/reset
- timing-based measurement of detection and recovery
- discussion of task/queue/stack overhead

The project does **not** depend on specialized hardware for the main implementation, which keeps the scope controlled and improves the chance of delivering a polished final demo.

---

## System Concept
The prototype simulates a small critical RTOS system in which one function is considered safety-critical or correctness-critical. That function is replicated across multiple tasks. A monitoring task checks system health, while a voter task compares replica outputs. Controlled faults are injected during execution to test whether the system can detect and tolerate them.

The system is expected to:

1. run normally under periodic scheduling
2. experience a controlled transient fault
3. detect the fault through monitoring logic
4. recover from the fault or mask the incorrect output
5. continue operating correctly

---

## RTOS Concepts Demonstrated
This project is designed so the demo results can be directly tied to RTOS concepts during the presentation.

### 1. Tasks
Tasks are used for:
- critical function replicas
- monitoring/watchdog logic
- fault injection
- voting logic
- logging/measurement support

### 2. Priorities
Task priorities are used to reflect the importance of monitoring and critical execution. For example, the health monitoring task may run at a higher priority than noncritical support logic.

### 3. Queues
Queues are used for:
- passing replica outputs to the voter
- reporting status or events between tasks
- coordinating fault and recovery information

### 4. Synchronization
Mutexes or semaphores may be used to protect shared status tables, heartbeat records, or shared metrics data.

### 5. Periodic Scheduling
Tasks run periodically to simulate predictable RTOS behavior. This allows us to observe timing faults, missed heartbeats, and recovery delays.

### 6. Health Monitoring
A watchdog-style monitoring task checks whether critical tasks are still operating within expected timing constraints.

### 7. Fault Recovery
Recovery logic is used to reset or restart failed tasks after detection.

### 8. Fault Masking
Task replication plus majority voting shows how incorrect outputs can be masked even when one replica becomes faulty.

---

## Planned Architecture
The implementation is planned around the following logical modules:

- **Application/Replica Tasks**  
  Run the critical computation. Multiple replicas process the same logical input.

- **Monitor Task**  
  Tracks heartbeats and timing behavior to detect stalled or delayed tasks.

- **Fault Injector Task**  
  Introduces controlled transient faults to test the system.

- **Voter Task**  
  Compares replica outputs and selects the majority result.

- **Recovery Logic**  
  Handles restart/reset behavior after a fault is detected.

- **Metrics/Logging Support**  
  Measures detection latency, recovery time, and overhead.

---

## Planned Fault Scenarios
The initial fault scenarios are intentionally simple, controlled, and presentation-friendly.

### 1. Task Hang / Stalled Task
A task stops updating its heartbeat.  
**Concept shown:** watchdog detection of unresponsive tasks.

### 2. Missed Deadline / Timing Fault
A task is delayed beyond its expected timing window.  
**Concept shown:** RTOS timing constraints and health monitoring.

### 3. Incorrect Output from One Replica
One replica produces the wrong output for the same input.  
**Concept shown:** replication and majority voting.

### 4. Transient Fault Injection
A short-duration fault is injected to test whether the system can detect and recover without complete system failure.  
**Concept shown:** transient-fault recovery behavior.

---

## Planned Results
The results are designed to be **clear, feasible, and easy to show in the presentation**.

Instead of relying on vague claims, our results will focus on behaviors that can be directly observed and tied to RTOS concepts.

### Core Results We Expect to Show
- the system running normally under RTOS scheduling
- a fault being injected during execution
- the monitor detecting a fault
- a recovery action taking place
- one faulty replica being outvoted by the other replicas
- the system continuing operation after fault handling

### Measurable Results We Expect to Report
- **fault detection latency**  
  time from fault injection to detection

- **recovery time**  
  time from detection to restored task/system operation

- **execution overhead**  
  added time or workload caused by monitoring, replication, and voting

- **memory/resource overhead**  
  extra tasks, queue usage, and stack/resource requirements

- **replication tradeoff**  
  comparison of behavior with and without replication

These results are realistic for the FreeRTOS Windows simulation environment and are sufficient to support a clear technical presentation.

---

## Presentation-Friendly Results Strategy
A major design goal of this project is that the final results must be easy to explain during the presentation.

For that reason, the results will be structured around a few simple and visible demonstrations rather than too many small technical details.

### What We Want the Audience to Clearly See
1. **Normal operation**  
   Tasks execute periodically and produce expected outputs.

2. **A fault occurs**  
   We deliberately inject a fault into one task.

3. **The RTOS-based system notices it**  
   The monitor detects the failure through heartbeat/timing checks.

4. **The system handles it**  
   The task is restarted/reset, or a faulty output is masked through majority voting.

5. **The system continues correctly**  
   The final output remains correct or normal operation is restored.

### Why This Helps the Presentation
This makes it easy to connect each result to a concept:
- heartbeat timeout → health monitoring
- task restart → recovery
- incorrect replica output → fault injection
- voted final result → majority voting
- added timing/resource cost → overhead tradeoff

This gives us a much clearer and stronger presentation than showing only code or only theory.

---

## Planned Evaluation
Our evaluation will focus on whether the fault-tolerance mechanisms actually improve robustness and what cost they introduce.

### Baseline Case
System runs without fault tolerance or with minimal protection.

### Fault-Tolerant Case
System runs with:
- monitoring/watchdog logic
- replicated critical task execution
- majority voting
- recovery support

### Comparison Focus
We plan to compare:
- normal behavior vs faulted behavior
- unprotected behavior vs protected behavior
- simpler system vs replicated/voted system

The goal is not to claim industrial-grade certification-level fault tolerance, but to demonstrate the tradeoff between improved reliability and added RTOS overhead in a clear and defensible way.

---

## Development Environment

### Primary Build and Runtime Environment
- **Visual Studio Community**
- **FreeRTOS Windows port/demo**

### Secondary Tools
- **VS Code** for repository setup, editing, documentation, and GitHub workflow
- **Git/GitHub** for collaboration and version control

### Why This Setup Was Chosen
This setup keeps development practical:
- Visual Studio is best for building and debugging the Windows FreeRTOS demo
- VS Code is convenient for repository organization and team collaboration
- the Windows FreeRTOS environment makes testing and demo preparation much easier than starting on hardware

---

## Repository Structure
```text
ProjectRTOS/
│
├── README.md
├── .gitignore
├── LICENSE
│
├── docs/
│   ├── architecture/
│   ├── presentation/
│   └── notes/
│
├── inc/
│   ├── app_config.h
│   ├── app_tasks.h
│   ├── monitor_task.h
│   ├── voter_task.h
│   ├── fault_injector.h
│   ├── recovery.h
│   └── metrics.h
│
├── src/
│   ├── main.c
│   ├── app_tasks.c
│   ├── monitor_task.c
│   ├── voter_task.c
│   ├── fault_injector.c
│   ├── recovery.c
│   └── metrics.c
│
├── project_files/
│   ├── visual_studio/
│   └── freertos_demo_base/
│
├── results/
│   ├── screenshots/
│   ├── logs/
│   └── measurements/
│
└── third_party/