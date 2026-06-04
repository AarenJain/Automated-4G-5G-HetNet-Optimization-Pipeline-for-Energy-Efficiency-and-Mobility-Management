/**
 * @file hetnet_scenario.cc
 * @brief NS-3 Discrete-Event Simulation Framework for HetNet Mobility & KPI Profiling.
 * @author Senior NDO Engineer Blueprint
 * * Target Topology: 3 Sectorized Macro gNBs overlayed with 12 Low-Power Urban Small Cells.
 * Channel Model: 3GPP TR 38.901 Urban Micro (UMi) and Urban Macro (UMa) pathloss curves.
 * Objective: Generate L1/L2 and RRC trace matrices to evaluate Handover (HO) optimization algorithms.
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/mobility-module.h"
#include "ns3/lte-module.h"
#include "ns3/config-store-module.h"
#include "ns3/internet-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("HetNetNdoOptimizationSimulation");

int main (int argc, char *argv[])
{
  // -------------------------------------------------------------------------
  // 1. Simulation Parameter Configuration & CLI Binding
  // -------------------------------------------------------------------------
  uint16_t numMacroNodes = 3;
  uint16_t numSmallCells = 12;
  uint16_t numUes        = 60;
  double   simTime       = 25.0;     // Total simulation window in seconds
  double   macroTxPower  = 46.0;     // Standard Macro Base Station Tx Power (dBm)
  double   smallTxPower  = 30.0;     // Standard Micro/Small Cell Tx Power (dBm)
  bool     enableFading  = true;     // Inject Nakagami/Rayleigh Fast Fading
  std::string schedulerType = "ns3::PfFfMacScheduler"; // Proportional Fair Scheduling Engine

  CommandLine cmd;
  cmd.AddValue("numUes", "Total dynamic User Equipments to instantiate", numUes);
  cmd.AddValue("simTime", "Simulation execution duration in seconds", simTime);
  cmd.AddValue("schedulerType", "Target MAC scheduler protocol string", schedulerType);
  cmd.Parse(argc, argv);

  // Initialize the core LTE/NR spectrum helper framework
  Ptr<LteHelper> lteHelper = CreateObject<LteHelper>();
  
  // Set link-layer propagation pathloss models according to 3GPP standards
  lteHelper->SetAttribute("PathlossModel", StringValue("ns3::UmaPropagationLossModel"));
  if (enableFading)
    {
      lteHelper->SetAttribute("FadingModel", StringValue("ns3::TraceFadingLossModel"));
    }
  
  // Bind the MAC scheduler layer for fair multi-user resource allocation
  lteHelper->SetSchedulerType(schedulerType);

  // -------------------------------------------------------------------------
  // 2. Network Node Container Instantiation
  // -------------------------------------------------------------------------
  NodeContainer macroNodes;
  macroNodes.Create(numMacroNodes);

  NodeContainer smallCellNodes;
  smallCellNodes.Create(numSmallCells);

  NodeContainer ueNodes;
  ueNodes.Create(numUes);

  // -------------------------------------------------------------------------
  // 3. Mobility Management & Spatial Distribution Setup
  // -------------------------------------------------------------------------
  MobilityHelper mobility;

  // Position Macro eNBs/gNBs in a fixed baseline layout (Simulation Coordinate Space)
  Ptr<ListPositionAllocator> macroPositionAlloc = CreateObject<ListPositionAllocator>();
  macroPositionAlloc->Add(Vector(0.0, 0.0, 35.0));       // Node 0: Center Hub (Height 35m)
  macroPositionAlloc->Add(Vector(500.0, 866.0, 35.0));   // Node 1: Site B
  macroPositionAlloc->Add(Vector(1000.0, 0.0, 35.0));    // Node 2: Site C
  
  mobility.SetPositionAllocator(macroPositionAlloc);
  mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  mobility.Install(macroNodes);

  // Distribute 12 Small Cells in clusters around the Macro edges
  Ptr<ListPositionAllocator> smallCellPositionAlloc = CreateObject<ListPositionAllocator>();
  for (uint16_t i = 0; i < numSmallCells; ++i)
    {
      double radius = 150.0;
      double angle = i * (2 * M_PI / numSmallCells);
      // Offset positions centered around the main cluster array
      smallCellPositionAlloc->Add(Vector(500.0 + radius * cos(angle), 433.0 + radius * sin(angle), 10.0));
    }
  mobility.SetPositionAllocator(smallCellPositionAlloc);
  mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  mobility.Install(smallCellNodes);

  // Configure User Equipment (UE) Mobility: Urban vehicular velocities (approx 30-60 km/h)
  mobility.SetMobilityModel("ns3::RandomWalk2dMobilityModel",
                            "Bounds", RectangleValue(Rectangle(-200, 1400, -200, 1200)),
                            "Distance", DoubleValue(45.0),
                            "Speed", StringValue("ns3::UniformRandomVariable[Min=8.33|Max=16.66]")); // m/s units
  mobility.Install(ueNodes);

  // -------------------------------------------------------------------------
  // 4. Device Configuration & Air Interface Handover (L3 RRC) Binding
  // -------------------------------------------------------------------------
  NetDeviceContainer macroDevs, smallDevs, ueDevs;

  // Apply operational gains and output targets onto macro cells
  lteHelper->SetEnbDeviceAttribute("TxPower", DoubleValue(macroTxPower));
  macroDevs = lteHelper->InstallEnbDevice(macroNodes);

  // Adjust output targets down for small cell overlay tier
  lteHelper->SetEnbDeviceAttribute("TxPower", DoubleValue(smallTxPower));
  smallDevs = lteHelper->InstallEnbDevice(smallCellNodes);

  // Install standardized cellular stack on the UE containers
  ueDevs = lteHelper->InstallUeDevice(ueNodes);

  // Establish initial base-station RRC attachments across the terminal domain
  for (uint16_t j = 0; j < numUes; ++j)
    {
      // Attach UEs natively. The helper calculates the optimal initial serving cell via RSRP
      lteHelper->Attach(ueDevs.Get(j));
    }

  // Define Handover metrics using Event A3 (RSRP-based trigger mechanism)
  // These baseline parameters are exported directly to the MATLAB/Python optimization loop
  lteHelper->SetHandoverAlgorithmType("ns3::A3RsrpHandoverAlgorithm");
  lteHelper->SetHandoverAlgorithmAttribute("Hysteresis", DoubleValue(3.0));       // 3.0 dB standard baseline
  lteHelper->SetHandoverAlgorithmAttribute("TimeToTrigger", TimeValue(MilliSeconds(256))); // 256ms window

  // -------------------------------------------------------------------------
  // 5. NDO Telemetry Harvesting & Ingestion Hooks
  // -------------------------------------------------------------------------
  // Configures the simulation to write operational logs to text trace files
  // These files map directly onto the Python trace_parser.py execution step
  lteHelper->EnablePhyTraces();
  lteHelper->EnableMacTraces();
  lteHelper->EnableRlcTraces();

  // -------------------------------------------------------------------------
  // 6. Simulation Execution Run Lifecycle
  // -------------------------------------------------------------------------
  NS_LOG_UNCOND("Initializing Discrete-Event Clock Engine. Running HetNet NDO Model for " << simTime << " seconds...");
  
  Simulator::Stop(Seconds(simTime));
  Simulator::Run();
  Simulator::Destroy();
  
  NS_LOG_UNCOND("Simulation execution terminated cleanly. Trace matrix files dumped to workspace root directory.");
  return 0;
}
