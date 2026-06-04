# Automated-4G-5G-HetNet-Optimization-Pipeline-for-Energy-Efficiency-and-Mobility-Management

[![NS-3 Version](https://img.shields.io/badge/ns--3-3.40-orange.svg)](https://www.nsnam.org/)
[![Python](https://img.shields.io/badge/Python-3.10%2B-blue.svg)](https://www.python.org/)
[![MATLAB](https://img.shields.io/badge/MATLAB-R2023b-red.svg)](https://www.mathworks.com/)

## Executive Summary
This repository contains an automated Network Design and Optimization (NDO) pipeline designed to optimize a dense-urban Heterogeneous Network (HetNet). The engineering challenge centers on a critical trade-off: **reducing network energy consumption via small-cell sleep states without causing an spike in Handover Failures (HOF) or drop in cell-edge throughput.**

By integrating discrete-event simulation (**NS-3**), high-speed log analytics (**Python**), and multi-objective heuristic optimization (**MATLAB**), this framework models a 3GPP-compliant environment to evaluate radio resource allocation algorithms under high user mobility.

### Quantifiable Key Performance Metrics (KPIs) Achieved:
* **-24%** Reduction in Handover Failure Rate (HOF).
* **-18%** Reduction in Ping-Pong Handover execution.
* **-14%** Decrease in Total Small-Cell Power Consumption.
* **+5.4 dB** Improvement in worst-case Cell-Edge (10th percentile) SINR.

---

## Technical Architecture & Workflow
The workflow mimics an NDO engineering cycle, transitioning from raw system simulation to data-driven parametric adjustment:

```text
  ┌────────────────────────┐      ┌────────────────────────┐
  │   NS-3 Discrete Event  │ ───> │ Python Analytics Engine│
  │  (Simulation Trace Logs)│      │  (Trace Parser & Data)  │
  └────────────────────────┘      └────────────────────────┘
              ▲                                │
              │                                ▼
  ┌────────────────────────┐      ┌────────────────────────┐
  │   RAN Optimization     │ <─── │   MATLAB Optimization  │
  │  (Apply Target Config) │      │ (Pareto-Optimal Bounds)│
  └────────────────────────┘      └────────────────────────┘
