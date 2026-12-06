#pragma once

/***************************************************************
 * This source files comes from the xLights project
 * https://www.xlights.org
 * https://github.com/xLightsSequencer/xLights
 * See the github commit history for a record of contributing
 * developers.
 * Copyright claimed based on commit dates recorded in Github
 * License: https://github.com/xLightsSequencer/xLights/blob/master/License.txt
 **************************************************************/

// The output configuration of a cloud controller: a board that has no upload
// API of its own and downloads its settings from the cloud bucket, next to the
// sequence it plays. The port mapping is the one "Upload Outputs" computes
// (UDController), written as a small JSON file the board can parse with a
// fixed buffer.

#include <cstdint>
#include <string>
#include <vector>

class Controller;
class ControllerEthernet;
class DiscoveredData;
class ModelManager;
class OutputManager;

namespace CloudControllerConfig {

constexpr const char* VENDOR = "FrenchMakers";
// 6 ports and a DMX port.
constexpr const char* F407_MODEL = "FRF407";
// "16 Ports" of 1300 pixels, or "32 Ports" of 800.
constexpr const char* H753_MODEL = "FRH753";
// What the board answers FPP pings with (byte 9).
constexpr int FPP_TYPE_ID = 0xC5;
// The board keeps the controller name in a fixed buffer.
constexpr size_t MAX_NAME_LENGTH = 32;
// All ports are clocked out together, so a frame lasts as long as the longest
// port on the wire (start nulls + pixels x group + end nulls) plus the reset.
constexpr int WIRE_US_PER_PIXEL = 30;
constexpr int WIRE_RESET_US = 350;
// What the board can read: channels per frame x frames per second.
constexpr int MAX_CHANNELS_PER_SECOND = 500000;

bool IsCloudController(const Controller* controller);

// What FPP.cpp asks about a discovered device, so the board specific code stays here.
bool IsBoardType(int fppTypeId);
// Sets up a board FPP discovery found: DDP, board identifier from the uuid, vendor, model and variant.
void SetUpDiscovered(DiscoveredData* inst, bool created);
// A board plays mp3 audio only.
bool PlaysMedia(const std::string& mediaPath);

// The model a board names in its FPP ping ("FRF407", "FRH753", or an older name
// that contains F407 or H753), or empty when it names neither.
std::string BoardModelFromPing(const std::string& pingModel);
// The variant a newly discovered board of that model gets.
std::string DefaultVariant(const std::string& model);

// A board's identifier: its model, "-" and 6 hex digits
// ("FRH753-A1B2C3"). It names the board for the cloud whatever the controller
// is called, and boards answer FPP pings with it as their uuid.
std::string NormalizeBoardId(const std::string& boardId);
bool IsValidBoardId(const std::string& boardId);
// "FRH753" for "FRH753-A1B2C3"; empty when the identifier is not valid.
std::string BoardModelFromId(const std::string& boardId);
// The Ethernet controller with that board identifier, other than except.
ControllerEthernet* FindByBoardId(OutputManager* om, const std::string& boardId, const Controller* except = nullptr);
// The show's controller a discovered board is, or nullptr: the one with its
// identifier, else the cloud controller at its IP that has none yet, which
// then takes it. Its name is left alone; when the board answered pings at a new
// address (pingable), the controller follows it.
ControllerEthernet* AdoptDiscoveredBoard(OutputManager* om, const ControllerEthernet* discovered, bool pingable = false);

// "controllers/<name>.json", the name made safe for an object key.
std::string ObjectKey(const std::string& controllerName);

// What limits the frame rate a board can keep up with.
struct Timing {
    int longestWire = 0;   // pixels on the wire of the longest port: start nulls + pixels x group + end nulls
    int longestPort = 0;
    int totalChannels = 0; // channels per frame
};

// Why the board cannot play frames of frameMs; empty when it can or frameMs <= 0.
std::vector<std::string> TimingWarnings(const Timing& timing, int frameMs);

// The configuration as JSON, or an empty string and error when the ports do
// not fit the controller's capabilities. frameMs > 0 is the frame time of the
// sequence the board will play; ports it cannot keep up with add warnings.
// The same layout always gives the same bytes, so a board can tell an
// unchanged configuration by its hash.
std::string Build(Controller* controller, OutputManager* om, ModelManager* mm, std::string& error,
                  int frameMs = 0, std::vector<std::string>* warnings = nullptr, Timing* timing = nullptr);

struct File {
    std::string controller;
    std::string board; // the board identifier, empty when the board is found by the controller name
    std::string key;
    uint32_t startChannel = 0; // 1-based, absolute
    uint32_t channels = 0;
    std::string json;
    std::string error; // set instead of json when the configuration could not be built
    std::vector<std::string> warnings;
    Timing timing;
};

// One file for every active cloud controller. Two controllers set to the same
// board both get an error: the cloud could not tell which one the board plays.
std::vector<File> BuildAll(OutputManager* om, ModelManager* mm, int frameMs = 0);

} // namespace CloudControllerConfig
