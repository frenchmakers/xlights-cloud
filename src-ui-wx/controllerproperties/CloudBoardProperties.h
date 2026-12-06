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

// The "Board ID" property of a FrenchMakers controller, kept out of
// ControllerEthernetPropertyAdapter.cpp.

#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/props.h>
#include <wx/settings.h>

#include "controllers/CloudControllerConfig.h"
#include "outputs/ControllerEthernet.h"
#include "outputs/OutputManager.h"

namespace CloudBoardProperties {

inline void Add(wxPropertyGrid* grid, const ControllerEthernet& eth) {
    wxPGProperty* p = grid->Append(new wxStringProperty("Board ID", "BoardId", eth.GetBoardId()));
    p->SetHelpString(_("The identifier of the board (for example FRH753-A1B2C3). Discovery fills it in; the board keeps playing this controller when it is renamed."));
}

inline void Update(wxPropertyGrid* grid, const ControllerEthernet& eth) {
    if (wxPGProperty* p = grid->GetProperty("BoardId")) {
        const bool cloud = CloudControllerConfig::IsCloudController(&eth);
        p->Hide(!cloud);
        if (cloud) {
            p->SetValue(eth.GetBoardId());
        }
    }
}

// True when the event was the Board ID.
inline bool Handle(const wxString& name, const wxPropertyGridEvent& event, ControllerEthernet& eth) {
    if (name != "BoardId") {
        return false;
    }
    eth.SetBoardId(CloudControllerConfig::NormalizeBoardId(event.GetValue().GetString().ToStdString()));
    return true;
}

inline void Validate(wxPropertyGrid* grid, const ControllerEthernet& eth, OutputManager* om) {
    wxPGProperty* p = grid->GetPropertyByName("BoardId");
    if (p == nullptr || !CloudControllerConfig::IsCloudController(&eth)) {
        return;
    }
    const std::string& id = eth.GetBoardId();
    const bool bad = !id.empty() && (!CloudControllerConfig::IsValidBoardId(id) || CloudControllerConfig::FindByBoardId(om, id, &eth) != nullptr);
    p->SetBackgroundColour(bad ? *wxRED : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX));
}

} // namespace CloudBoardProperties
