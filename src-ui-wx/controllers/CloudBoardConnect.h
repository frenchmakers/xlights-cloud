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

// The FPP Connect row of a FrenchMakers board, kept out of FPPConnectDialog.cpp.

#include <wx/checkbox.h>
#include <wx/combobox.h>
#include <wx/stattext.h>

#include "controllers/FPP.h"
#include "utils/string_utils.h"

namespace CloudBoardConnect {

inline void AddRowWidgets(wxWindow* parent, const FPP* inst, const std::string& mediaName, const std::string& playlistName,
                          wxWindow*& mediaWidget, wxWindow*& playlistWidget, bool& playlistExpands) {
    // As a MultiSync remote the board only needs the sequences: the master plays the audio and the playlist.
    const bool remote = StartsWith(inst->mode, "remote");
    auto* media = new wxCheckBox(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, mediaName);
    media->SetValue(!remote);
    mediaWidget = media;
    if (remote) {
        playlistWidget = new wxStaticText(parent, wxID_ANY, "");
        return;
    }
    // The board plays one playlist, named after the controller.
    auto* playlist = new wxComboBox(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, nullptr, wxTE_PROCESS_ENTER, wxDefaultValidator, playlistName);
    playlist->Append(wxString());
    playlist->Append(inst->hostName);
    playlist->SetSelection(1);
    wxFont font = playlist->GetFont();
    font.SetPointSize(font.GetPointSize() - 2);
    playlist->SetFont(font);
    playlistWidget = playlist;
    playlistExpands = true;
}

} // namespace CloudBoardConnect
