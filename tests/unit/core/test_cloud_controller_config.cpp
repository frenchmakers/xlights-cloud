#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <pugixml.hpp>

#include "controllers/CloudControllerConfig.h"
#include "controllers/ControllerCaps.h"
#include "models/Model.h"
#include "models/ModelManager.h"
#include "outputs/ControllerEthernet.h"
#include "outputs/Output.h"
#include "outputs/OutputManager.h"
#include "utils/FileUtils.h"

namespace {

std::filesystem::path RepoResourcesDir() {
    // this file lives in tests/unit/core/
    return std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "resources";
}

// A shipped FrenchMakers board (the FRF407 unless told otherwise) with an 18000 channel DDP input.
struct CloudShow {
    std::string prevResources;
    OutputManager om;
    ModelManager mm{ &om };
    ControllerEthernet* ctl = nullptr;

    explicit CloudShow(const std::string& model = CloudControllerConfig::F407_MODEL, const std::string& variant = "6 Ports") {
        prevResources = FileUtils::GetResourcesDir();
        ControllerCaps::UnloadControllers();
        FileUtils::SetResourcesDir(RepoResourcesDir().string());
        ControllerCaps::LoadControllers();

        ctl = new ControllerEthernet(&om, false);
        ctl->SetName("frenchmakers");
        ctl->SetIP("192.168.1.50");
        ctl->SetProtocol(OUTPUT_DDP);
        ctl->SetVendor(CloudControllerConfig::VENDOR);
        ctl->SetModel(model);
        ctl->SetVariant(variant);
        ctl->SetAutoLayout(false);
        ctl->GetOutputs().front()->SetChannels(18000);
        om.AddController(ctl);
        om.SomethingChanged();
    }
    ~CloudShow() {
        ControllerCaps::UnloadControllers();
        FileUtils::SetResourcesDir(prevResources);
    }

    void OnPort(const std::string& name, int port, int nodes, const std::string& startChannel, const std::string& extraCC = "") {
        std::string xml = "<model name=\"" + name + "\" DisplayAs=\"Single Line\" parm1=\"1\" parm2=\"" + std::to_string(nodes) +
                          "\" parm3=\"1\" StringType=\"RGB Nodes\" StartChannel=\"" + startChannel +
                          "\" Controller=\"frenchmakers\"><ControllerConnection Protocol=\"ws2811\" Port=\"" + std::to_string(port) + "\" " +
                          extraCC + "/></model>";
        pugi::xml_document doc;
        REQUIRE(doc.load_string(xml.c_str()));
        REQUIRE(mm.createAndAddModel(doc.first_child(), 100, 100) != nullptr);
    }
    // A DMX fixture of `channels` channels (a channel block) on serial port `port`.
    void OnSerial(const std::string& name, int port, int channels, const std::string& startChannel) {
        std::string xml = "<model name=\"" + name + "\" DisplayAs=\"Channel Block\" parm1=\"" + std::to_string(channels) +
                          "\" parm2=\"1\" parm3=\"1\" StringType=\"Single Color White\" StartChannel=\"" + startChannel +
                          "\" Controller=\"frenchmakers\"><ControllerConnection Protocol=\"dmx\" Port=\"" + std::to_string(port) + "\"/></model>";
        pugi::xml_document doc;
        REQUIRE(doc.load_string(xml.c_str()));
        REQUIRE(mm.createAndAddModel(doc.first_child(), 100, 100) != nullptr);
    }
    void Recalc() {
        om.SomethingChanged();
        mm.RecalcStartChannels();
    }
};

} // namespace

TEST_CASE("Cloud controller object keys are safe", "[controllers][cloud]") {
    CHECK(CloudControllerConfig::ObjectKey("frenchmakers") == "controllers/frenchmakers.json");
    CHECK(CloudControllerConfig::ObjectKey("Garage tree/2") == "controllers/Garage_tree_2.json");
    CHECK(CloudControllerConfig::ObjectKey("") == "controllers/controller.json");
    CHECK(CloudControllerConfig::ObjectKey("..") == "controllers/controller.json");
}

TEST_CASE("Cloud controller config lists the ports Upload Outputs would send", "[controllers][cloud]") {
    CloudShow show;
    REQUIRE(ControllerCaps::GetControllerConfig(show.ctl) != nullptr);
    show.OnPort("Roof", 1, 100, "!frenchmakers:1", "colorOrder=\"GRB\" Brightness=\"50\" nullNodes=\"2\" Reverse=\"1\"");
    show.OnPort("Tree", 3, 400, "!frenchmakers:1201");
    show.Recalc();

    std::string error;
    std::string text = CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error);
    INFO(error);
    REQUIRE_FALSE(text.empty());
    auto j = nlohmann::json::parse(text);

    CHECK(j["controller"] == "frenchmakers");
    CHECK(j["ip"] == "192.168.1.50");
    CHECK(j["input"]["protocol"] == OUTPUT_DDP);
    CHECK(j["input"]["startChannel"] == 1);
    CHECK(j["input"]["channels"] == 18000);
    CHECK_FALSE(j.contains("generated"));
    CHECK(j["serialPorts"].empty());

    REQUIRE(j["pixelPorts"].size() == 2);
    auto roof = j["pixelPorts"][0];
    CHECK(roof["port"] == 1);
    CHECK(roof["protocol"] == "ws2811");
    CHECK(roof["startChannel"] == 1);
    CHECK(roof["channels"] == 300);
    CHECK(roof["pixels"] == 100);
    CHECK(roof["colorOrder"] == "GRB");
    CHECK(roof["brightness"] == 50);
    CHECK(roof["startNulls"] == 2);
    CHECK(roof["reverse"] == true);

    auto tree = j["pixelPorts"][1];
    CHECK(tree["port"] == 3);
    CHECK(tree["startChannel"] == 1201);
    CHECK(tree["pixels"] == 400);
    CHECK(tree["colorOrder"] == "");
    CHECK(tree["brightness"] == show.ctl->GetDefaultBrightnessUnderFullControl());
    CHECK(tree["reverse"] == false);
}

TEST_CASE("Cloud controller config refuses ports the board cannot drive", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("TooLong", 1, 1301, "!frenchmakers:1");
    show.Recalc();

    std::string error;
    CHECK(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error).empty());
    CHECK_FALSE(error.empty());
}

TEST_CASE("Only active FrenchMakers controllers get a config file", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Roof", 1, 10, "!frenchmakers:1");
    show.Recalc();

    auto files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].key == "controllers/frenchmakers.json");
    CHECK(files[0].startChannel == 1);
    CHECK(files[0].channels == 18000);
    CHECK(files[0].error.empty());

    show.ctl->SetVendor("ESPixelStick");
    CHECK(CloudControllerConfig::BuildAll(&show.om, &show.mm).empty());

    show.ctl->SetVendor(CloudControllerConfig::VENDOR);
    show.ctl->SetActive("Inactive");
    CHECK(CloudControllerConfig::BuildAll(&show.om, &show.mm).empty());
}

TEST_CASE("Cloud controller config refuses ports and names the board cannot hold", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Port7", 7, 10, "!frenchmakers:1");
    show.Recalc();
    std::string error;
    CHECK(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error).empty());
    CHECK_FALSE(error.empty());

    CloudShow named;
    named.ctl->SetName(std::string(CloudControllerConfig::MAX_NAME_LENGTH + 1, 'x'));
    error.clear();
    CHECK(CloudControllerConfig::Build(named.ctl, &named.om, &named.mm, error).empty());
    CHECK(error.find("32") != std::string::npos);
}

TEST_CASE("Cloud controller config warns when the frame rate is too high for the board", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Long", 1, 900, "!frenchmakers:1");
    show.Recalc();

    std::string error;
    std::vector<std::string> warnings;
    // (25000 - 350) / 30 = 821 pixels per port at 40 fps
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error, 25, &warnings).empty());
    REQUIRE(warnings.size() == 1);
    CHECK(warnings[0].find("Port 1") != std::string::npos);
    CHECK(warnings[0].find("821") != std::string::npos);

    warnings.clear();
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error, 50, &warnings).empty());
    CHECK(warnings.empty());

    warnings.clear();
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error, 0, &warnings).empty());
    CHECK(warnings.empty());
}

TEST_CASE("Cloud controller config warns when the board cannot read that many channels", "[controllers][cloud]") {
    CloudShow show;
    for (int p = 1; p <= 6; p++) {
        show.OnPort("P" + std::to_string(p), p, 800, "!frenchmakers:" + std::to_string((p - 1) * 2400 + 1));
    }
    show.Recalc();

    std::string error;
    std::vector<std::string> warnings;
    // 6 x 800 x 3 = 14400 channels, 12500 at most at 40 fps
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error, 25, &warnings).empty());
    REQUIRE(warnings.size() == 1);
    CHECK(warnings[0].find("14400") != std::string::npos);
    CHECK(warnings[0].find("12500") != std::string::npos);

    warnings.clear();
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error, 50, &warnings).empty());
    CHECK(warnings.empty());
}

TEST_CASE("Cloud controller timing is kept for each sequence's frame rate", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Long", 2, 900, "!frenchmakers:1");
    show.Recalc();

    auto files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].timing.longestPort == 2);
    CHECK(files[0].timing.longestWire == 900);
    CHECK(files[0].timing.totalChannels == 2700);
    CHECK(files[0].warnings.empty());

    auto at40 = CloudControllerConfig::TimingWarnings(files[0].timing, 25);
    REQUIRE(at40.size() == 1);
    CHECK(at40[0].find("Port 2") != std::string::npos);
    CHECK(CloudControllerConfig::TimingWarnings(files[0].timing, 50).empty());
    CHECK(CloudControllerConfig::TimingWarnings(files[0].timing, 0).empty());
}

TEST_CASE("Cloud controller config carries gamma, nulls, grouping, direction and the DMX port", "[controllers][cloud]") {
    CloudShow show;
    show.ctl->SetDefaultGammaUnderFullControl(2.2F);
    show.OnPort("Gamma", 1, 50, "!frenchmakers:1");
    show.OnPort("Shaped", 2, 40, "!frenchmakers:151", "gamma=\"1.8\" nullNodes=\"3\" endNullNodes=\"2\" groupCount=\"2\" Reverse=\"1\"");
    show.OnSerial("Fixture", 1, 7, "!frenchmakers:271");
    show.Recalc();

    std::string error;
    std::string text = CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error);
    INFO(error);
    REQUIRE_FALSE(text.empty());
    INFO(text);
    auto j = nlohmann::json::parse(text);

    REQUIRE(j["pixelPorts"].size() == 2);
    auto gamma = j["pixelPorts"][0];
    REQUIRE(gamma["gamma"].is_number_float());
    CHECK(gamma["gamma"].get<double>() == Catch::Approx(2.2)); // the controller default, not truncated to 2
    CHECK(text.find("\"gamma\":2.2,") != std::string::npos); // written as the user typed it
    CHECK(gamma["groupCount"] == 1);
    CHECK(gamma["startNulls"] == 0);
    CHECK(gamma["reverse"] == false);

    auto shaped = j["pixelPorts"][1];
    CHECK(shaped["gamma"].get<double>() == Catch::Approx(1.8));
    CHECK(shaped["startNulls"] == 3);
    CHECK(shaped["endNulls"] == 2);
    CHECK(shaped["groupCount"] == 2);
    CHECK(shaped["reverse"] == true);

    REQUIRE(j["serialPorts"].size() == 1);
    auto dmx = j["serialPorts"][0];
    CHECK(dmx["port"] == 1);
    CHECK(dmx["protocol"] == "DMX");
    CHECK(dmx["startChannel"] == 271);
    CHECK(dmx["channels"] == 7);
}

TEST_CASE("Cloud controller config without gamma anywhere writes 1.0", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Plain", 1, 10, "!frenchmakers:1");
    show.Recalc();
    std::string error;
    auto j = nlohmann::json::parse(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error));
    CHECK(j["pixelPorts"][0]["gamma"].get<double>() == Catch::Approx(1.0));
    CHECK(j["serialPorts"].empty());
}

TEST_CASE("The board takes one DMX universe at most", "[controllers][cloud]") {
    CloudShow show;
    show.OnSerial("Big", 1, 513, "!frenchmakers:1");
    show.Recalc();
    std::string error;
    CHECK(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error).empty());
    CHECK_FALSE(error.empty());
}

TEST_CASE("Cloud boards are told apart by the model their ping names", "[controllers][cloud]") {
    using CloudControllerConfig::BoardModelFromPing;
    CHECK(BoardModelFromPing("FRF407") == "FRF407");
    CHECK(BoardModelFromPing("FRH753") == "FRH753");
    // firmware from before the names were settled
    CHECK(BoardModelFromPing("STM32F407 board") == "FRF407");
    CHECK(BoardModelFromPing("STM32H753 board") == "FRH753");
    CHECK(BoardModelFromPing("").empty());
    CHECK(BoardModelFromPing("Raspberry Pi 4").empty());
    CHECK(CloudControllerConfig::DefaultVariant("FRF407") == "6 Ports");
    CHECK(CloudControllerConfig::DefaultVariant("FRH753") == "16 Ports");
}

TEST_CASE("A show saved with the old board name opens as an FRF407", "[controllers][cloud]") {
    CloudShow show;
    pugi::xml_document doc;
    REQUIRE(doc.load_string(R"(<Controller Id="2" Name="old" Type="Ethernet" Protocol="DDP" IP="192.168.1.51" Vendor="FrenchMakers" Model="STM32 Cloud Pixel" Variant="6 Ports" ActiveState="Active"><network NetworkType="DDP" ComPort="192.168.1.51" BaudRate="2" MaxChannels="18000"/></Controller>)"));
    Controller* c = Controller::Create(&show.om, doc.first_child(), "");
    REQUIRE(c != nullptr);
    CHECK(c->GetVendor() == "FrenchMakers");
    CHECK(c->GetModel() == "FRF407");
    CHECK(c->GetVariant() == "6 Ports");
    CHECK(ControllerCaps::GetControllerConfig(c) != nullptr);
    delete c;
}

TEST_CASE("The FRF407 drives 1300 pixels on each of its 6 ports", "[controllers][cloud]") {
    CloudShow show;
    show.OnPort("Long", 6, 1300, "!frenchmakers:1");
    show.Recalc();
    std::string error;
    CHECK_FALSE(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error).empty());
    INFO(error);
}

TEST_CASE("The FRH753 16 Ports variant drives 1300 pixels on ports 1 to 16", "[controllers][cloud]") {
    CloudShow show(CloudControllerConfig::H753_MODEL, "16 Ports");
    REQUIRE(ControllerCaps::GetControllerConfig(show.ctl) != nullptr);
    show.OnPort("P1", 1, 1300, "!frenchmakers:1");
    show.OnPort("P16", 16, 1300, "!frenchmakers:3901");
    show.Recalc();
    std::string error;
    std::string text = CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error);
    INFO(error);
    REQUIRE_FALSE(text.empty());
    auto j = nlohmann::json::parse(text);
    CHECK(j["model"] == "FRH753");
    REQUIRE(j["pixelPorts"].size() == 2);
    CHECK(j["pixelPorts"][1]["port"] == 16);
    CHECK(j["pixelPorts"][1]["pixels"] == 1300);

    CloudShow tooLong(CloudControllerConfig::H753_MODEL, "16 Ports");
    tooLong.OnPort("P1", 1, 1301, "!frenchmakers:1");
    tooLong.Recalc();
    error.clear();
    CHECK(CloudControllerConfig::Build(tooLong.ctl, &tooLong.om, &tooLong.mm, error).empty());

    CloudShow port17(CloudControllerConfig::H753_MODEL, "16 Ports");
    port17.OnPort("P17", 17, 10, "!frenchmakers:1");
    port17.Recalc();
    error.clear();
    CHECK(CloudControllerConfig::Build(port17.ctl, &port17.om, &port17.mm, error).empty());
}

TEST_CASE("The FRH753 32 Ports variant drives 800 pixels on every port and has no DMX port yet", "[controllers][cloud]") {
    CloudShow show(CloudControllerConfig::H753_MODEL, "32 Ports");
    REQUIRE(ControllerCaps::GetControllerConfig(show.ctl) != nullptr);
    show.OnPort("P1", 1, 800, "!frenchmakers:1");
    show.OnPort("P32", 32, 800, "!frenchmakers:2401");
    show.Recalc();
    std::string error;
    std::string text = CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error);
    INFO(error);
    REQUIRE_FALSE(text.empty());
    auto j = nlohmann::json::parse(text);
    REQUIRE(j["pixelPorts"].size() == 2);
    CHECK(j["pixelPorts"][1]["port"] == 32);

    CloudShow tooLong(CloudControllerConfig::H753_MODEL, "32 Ports");
    tooLong.OnPort("P1", 1, 801, "!frenchmakers:1");
    tooLong.Recalc();
    error.clear();
    CHECK(CloudControllerConfig::Build(tooLong.ctl, &tooLong.om, &tooLong.mm, error).empty());

    CloudShow dmx(CloudControllerConfig::H753_MODEL, "32 Ports");
    dmx.OnSerial("Fixture", 1, 7, "!frenchmakers:1");
    dmx.Recalc();
    error.clear();
    CHECK(CloudControllerConfig::Build(dmx.ctl, &dmx.om, &dmx.mm, error).empty());
}

TEST_CASE("Every FrenchMakers board takes DDP or E1.31, DDP first", "[controllers][cloud]") {
    struct Board { std::string model, variant; int maxUniverses; };
    for (const auto& [model, variant, maxUniverses] : std::vector<Board>{
             { CloudControllerConfig::F407_MODEL, "6 Ports", 32 },
             { CloudControllerConfig::H753_MODEL, "16 Ports", 160 },
             { CloudControllerConfig::H753_MODEL, "32 Ports", 160 } }) {
        CloudShow show(model, variant);
        auto* caps = ControllerCaps::GetControllerConfig(show.ctl);
        REQUIRE(caps != nullptr);
        INFO(model << " " << variant);
        CHECK(caps->GetInputProtocols() == std::vector<std::string>{ "ddp", "e131" });
        CHECK(caps->GetPreferredInputProtocol() == "DDP");
        CHECK(caps->GetMaxInputE131Universes() == maxUniverses);
    }
}

TEST_CASE("Cloud controller config carries the E1.31 universes", "[controllers][cloud]") {
    CloudShow show(CloudControllerConfig::H753_MODEL, "16 Ports");
    show.ctl->SetProtocol(OUTPUT_E131);
    show.ctl->GetOutputs().front()->SetUniverse(10);
    show.ctl->GetOutputs().front()->SetChannels(510);
    REQUIRE(show.ctl->SetChannelSize(1200));
    show.om.SomethingChanged();
    show.OnPort("Roof", 1, 400, "!frenchmakers:1");
    show.Recalc();

    std::string error;
    std::string text = CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error);
    INFO(error);
    REQUIRE_FALSE(text.empty());
    auto j = nlohmann::json::parse(text);
    CHECK(j["input"]["protocol"] == OUTPUT_E131);
    CHECK(j["input"]["universe"] == 10);
    CHECK(j["input"]["universes"] == 3);
    CHECK(j["input"]["channels"] == 1530);
    REQUIRE(j["pixelPorts"].size() == 1);
    CHECK(j["pixelPorts"][0]["pixels"] == 400);
}

TEST_CASE("Cloud controller config asks for the board model when it is missing", "[controllers][cloud]") {
    for (const char* variant : { "", "8 Ports" }) {
        INFO(variant);
        CloudShow show("", variant);
        show.OnPort("Roof", 1, 10, "!frenchmakers:1");
        show.Recalc();
        std::string error;
        CHECK(CloudControllerConfig::Build(show.ctl, &show.om, &show.mm, error).empty());
        CHECK(error.find("FRF407 or FRH753") != std::string::npos);
    }
    CloudShow h753(CloudControllerConfig::H753_MODEL, "");
    std::string error;
    CHECK(CloudControllerConfig::Build(h753.ctl, &h753.om, &h753.mm, error).empty());
    CHECK(error.find("variant") != std::string::npos);
}

TEST_CASE("Board identifiers are the model and 6 hex digits", "[controllers][cloud][board]") {
    using namespace CloudControllerConfig;
    CHECK(NormalizeBoardId(" frh753-a1b2c3\n") == "FRH753-A1B2C3");
    CHECK(IsValidBoardId("FRH753-A1B2C3"));
    CHECK(IsValidBoardId("FRF407-A1B2C3"));
    CHECK_FALSE(IsValidBoardId(""));
    CHECK_FALSE(IsValidBoardId("frh753-a1b2c3"));
    CHECK_FALSE(IsValidBoardId("FRH753-0B692"));
    CHECK_FALSE(IsValidBoardId("FRH753-A1B2C3D"));
    CHECK_FALSE(IsValidBoardId("FRH753-0B692G"));
    CHECK_FALSE(IsValidBoardId("FR-A1B2C3"));
    CHECK_FALSE(IsValidBoardId("XXH753-A1B2C3"));
    CHECK_FALSE(IsValidBoardId("STM32-0123456789AB"));
    CHECK(BoardModelFromId("FRH753-A1B2C3") == "FRH753");
    CHECK(BoardModelFromId("STM32-0123456789AB").empty());
}

TEST_CASE("The board identifier is saved with the controller and survives a rename", "[controllers][cloud][board]") {
    CloudShow show;
    pugi::xml_document doc;
    auto root = doc.append_child("Networks");
    show.ctl->Save(root);
    CHECK(root.first_child().attribute("BoardId").empty());

    show.ctl->SetBoardId("FRF407-A1B2C3");
    show.ctl->SetName("jardin");
    pugi::xml_document doc2;
    auto root2 = doc2.append_child("Networks");
    show.ctl->Save(root2);
    CHECK(std::string(root2.first_child().attribute("BoardId").as_string()) == "FRF407-A1B2C3");
    Controller* c = Controller::Create(&show.om, root2.first_child(), "");
    auto* eth = dynamic_cast<ControllerEthernet*>(c);
    REQUIRE(eth != nullptr);
    CHECK(eth->GetName() == "jardin");
    CHECK(eth->GetBoardId() == "FRF407-A1B2C3");

    std::unique_ptr<Controller> copy(show.ctl->Copy(&show.om));
    CHECK(dynamic_cast<ControllerEthernet*>(copy.get())->GetBoardId() == "FRF407-A1B2C3");
    ControllerEthernet other(&show.om, false);
    CHECK(other.UpdateFrom(show.ctl));
    CHECK(other.GetBoardId() == "FRF407-A1B2C3");
    delete c;
}

TEST_CASE("Cloud controller files carry the board identifier", "[controllers][cloud][board]") {
    CloudShow show;
    show.OnPort("Roof", 1, 10, "!frenchmakers:1");
    show.Recalc();
    auto files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].board.empty());

    show.ctl->SetBoardId("FRF407-A1B2C3");
    files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].board == "FRF407-A1B2C3");
    CHECK(files[0].error.empty());
    CHECK(files[0].warnings.empty());
    // the board does not read its identifier from its configuration
    CHECK_FALSE(nlohmann::json::parse(files[0].json).contains("board"));

    show.ctl->SetBoardId("FRH753-A1B2C3");
    files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].error.empty());
    REQUIRE(files[0].warnings.size() == 1);
    CHECK(files[0].warnings[0].find("FRH753") != std::string::npos);

    show.ctl->SetBoardId("FRF407-XYZ");
    files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 1);
    CHECK(files[0].json.empty());
    CHECK(files[0].error.find("FRF407-XXXXXX") != std::string::npos);
}

TEST_CASE("Two controllers set to the same board are both left out", "[controllers][cloud][board]") {
    CloudShow show;
    show.ctl->SetBoardId("FRF407-A1B2C3");
    auto* second = new ControllerEthernet(&show.om, false);
    second->SetName("facade");
    second->SetIP("192.168.1.51");
    second->SetProtocol(OUTPUT_DDP);
    second->SetVendor(CloudControllerConfig::VENDOR);
    second->SetModel(CloudControllerConfig::F407_MODEL);
    second->SetVariant("6 Ports");
    second->SetBoardId("FRF407-A1B2C3");
    show.om.AddController(second);
    show.Recalc();

    auto files = CloudControllerConfig::BuildAll(&show.om, &show.mm);
    REQUIRE(files.size() == 2);
    for (const auto& f : files) {
        INFO(f.controller);
        CHECK(f.json.empty());
        CHECK(f.error.find("FRF407-A1B2C3") != std::string::npos);
    }
    CHECK(files[0].error.find("facade") != std::string::npos);
    CHECK(files[1].error.find("frenchmakers") != std::string::npos);

    second->SetBoardId("FRF407-D4E5F6");
    for (const auto& f : CloudControllerConfig::BuildAll(&show.om, &show.mm)) {
        INFO(f.controller);
        CHECK(f.error.find("is also set") == std::string::npos);
    }
}

TEST_CASE("A discovered board finds its controller by identifier, whatever its name", "[controllers][cloud][board]") {
    using CloudControllerConfig::AdoptDiscoveredBoard;
    CloudShow show(CloudControllerConfig::H753_MODEL, "32 Ports");
    show.ctl->SetName("jardin");

    OutputManager discoveryOm; // discovery builds its controllers outside the show
    auto discovered = [&](const std::string& ip, const std::string& id) {
        auto d = std::make_unique<ControllerEthernet>(&discoveryOm, false);
        d->SetName("FRH753-A1B2C3");
        d->SetIP(ip);
        d->SetBoardId(id);
        return d;
    };

    SECTION("no identifier: Setup goes by IP and name as before") {
        auto d = discovered("192.168.1.50", "");
        CHECK(AdoptDiscoveredBoard(&show.om, d.get()) == nullptr);
    }
    SECTION("the cloud controller at that IP takes the identifier") {
        auto d = discovered("192.168.1.50", "FRH753-A1B2C3");
        CHECK(AdoptDiscoveredBoard(&show.om, d.get()) == show.ctl);
        CHECK(show.ctl->GetBoardId() == "FRH753-A1B2C3");
        CHECK(show.ctl->GetName() == "jardin");
        CHECK(show.ctl->GetVariant() == "32 Ports");
    }
    SECTION("a board that moved to another IP is still found") {
        show.ctl->SetBoardId("FRH753-A1B2C3");
        auto d = discovered("192.168.1.99", "FRH753-A1B2C3");
        CHECK(AdoptDiscoveredBoard(&show.om, d.get()) == show.ctl);
        CHECK(show.ctl->GetName() == "jardin");
    }
    SECTION("another board at that IP is not taken for it") {
        show.ctl->SetBoardId("FRH753-111111");
        auto d = discovered("192.168.1.50", "FRH753-A1B2C3");
        CHECK(AdoptDiscoveredBoard(&show.om, d.get()) == nullptr);
        CHECK(show.ctl->GetBoardId() == "FRH753-111111");
    }
    SECTION("a controller of another vendor at that IP is not taken for it") {
        show.ctl->SetVendor("ESPixelStick");
        auto d = discovered("192.168.1.50", "FRH753-A1B2C3");
        CHECK(AdoptDiscoveredBoard(&show.om, d.get()) == nullptr);
        CHECK(show.ctl->GetBoardId().empty());
    }
}
