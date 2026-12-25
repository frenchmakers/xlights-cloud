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

#include <map>
#include <wx/settings.h>
#include <wx/translation.h>
#include <pugixml.hpp>
#include "Color.h"
#include "XmlSerializer/BaseSerializingVisitor.h"

class xLightsFrame;

class ColorManager
{
    public:
        enum ColorNames
        {
            COLOR_TIMING1,
            COLOR_TIMING2,
            COLOR_TIMING3,
            COLOR_TIMING4,
            COLOR_TIMING5,
            COLOR_TIMING_DEFAULT,
            COLOR_EFFECT_DEFAULT,
            COLOR_EFFECT_SELECTED,
            COLOR_REFERENCE_EFFECT,
            COLOR_ROW_HEADER,
            COLOR_ROW_HEADER_TEXT,
            COLOR_ROW_HEADER_SELECTED,
            COLOR_GRID_DASHES,
            COLOR_GRIDLINES,
            COLOR_LABELS,
            COLOR_LABEL_OUTLINE,
            COLOR_PHRASES,
            COLOR_WORDS,
            COLOR_PHONEMES,
            COLOR_MODEL_DEFAULT,
            COLOR_MODEL_SELECTED,
            COLOR_MODEL_OVERLAP,
            COLOR_MODEL_NOT_ON_CONTROLLER,
            COLOR_MODEL_IN_VISUALISER,
            COLOR_LAYOUT_DASHES,
            COLOR_EFFECT_SELECTED_FIXED,
            COLOR_EFFECT_SELECTED_LOCKED,
            COLOR_REFERENCE_EFFECT_LOCKED,
            COLOR_WAVEFORM,
            COLOR_WAVEFORM_BACKGROUND,
            COLOR_WAVEFORM_SELECTED,
            COLOR_WAVEFORM_SELECTEDEFFECT,
            COLOR_DISABLED_EFFECT,
            COLOR_LOCKED_EFFECT,
            COLOR_EFFECT_SELECTED_DISABLED,
            COLOR_REFERENCE_EFFECT_DISABLED,
            COLOR_WAVEFORM_MOUSE_MARKER,
            COLOR_TEXT_UNSELECTED,
            COLOR_TEXT_HIGHLIGHTED,
            COLOR_IMPORT_COMPARE_BACKGROUND,
            COLOR_IMPORT_COMPARE_VENDOR,
            COLOR_IMPORT_COMPARE_LAYOUT,
            COLOR_IMPORT_COMPARE_UNLIT,
            NUM_COLORS
        };

        enum class ColorCategory {
            COLOR_CAT_TIMINGS,
            COLOR_CAT_EFFECT_GRID,
            COLOR_CAT_LAYOUT_TAB,
            COLOR_CAT_IMPORT_COMPARE
        };

        class ColorDefinition
        {
        public:
            ColorDefinition(ColorManager::ColorNames i,
                            const std::string &n,
                            const std::string &dn,
                            const xlColor &c,
                            ColorManager::ColorCategory cat) : id(i), name(n), display_name(dn), color(c), category(cat), systemColor(wxSYS_COLOUR_MAX) {}
            ColorDefinition(ColorManager::ColorNames i,
                            const std::string &n,
                            const std::string &dn,
                            const xlColor &c,
                            ColorManager::ColorCategory cat,
                            wxSystemColour sc) : id(i), name(n), display_name(dn), color(c), category(cat), systemColor(sc) {}
            
            ColorNames id;
            std::string name;
            std::string display_name;
            xlColor color;
            ColorCategory category;
            wxSystemColour systemColor;
        };

        ColorManager(xLightsFrame*);
        virtual ~ColorManager();

        static ColorManager* instance();

        void SysColorChanged();
        void RefreshColors();
        void ResetDefaults();
        const xlColor GetTimingColor(int colorIndex);
        void SetNewColor(std::string name, xlColor& color);
        xlColor GetColor(ColorNames name);
        const xlColor* GetColorPtr(ColorNames name);

        void Snapshot();
        bool RestoreSnapshot(); // true if that changed anything

        void Save(BaseSerializingVisitor& visitor) const;
        void Load(pugi::xml_node colors_node);
        wxColor CyanOrBlueOverride();
        wxColor LightOrMediumGreyOverride();

        void SetDirty();

        const ColorDefinition xLights_color[NUM_COLORS] =
        {
            { ColorManager::ColorNames::COLOR_TIMING1, "Timing1", wxTRANSLATE("Timing 1"), xlCYAN, ColorManager::ColorCategory::COLOR_CAT_TIMINGS },
            { ColorManager::ColorNames::COLOR_TIMING2, "Timing2", wxTRANSLATE("Timing 2"), xlRED, ColorManager::ColorCategory::COLOR_CAT_TIMINGS },
            { ColorManager::ColorNames::COLOR_TIMING3, "Timing3", wxTRANSLATE("Timing 3"), xlGREEN, ColorManager::ColorCategory::COLOR_CAT_TIMINGS },
            { ColorManager::ColorNames::COLOR_TIMING4, "Timing4", wxTRANSLATE("Timing 4"), xlBLUE, ColorManager::ColorCategory::COLOR_CAT_TIMINGS },
            { ColorManager::ColorNames::COLOR_TIMING5, "Timing5", wxTRANSLATE("Timing 5"), xlYELLOW, ColorManager::ColorCategory::COLOR_CAT_TIMINGS },

            { ColorManager::ColorNames::COLOR_TIMING_DEFAULT, "TimingDefault", wxTRANSLATE("Timings"), xlWHITE, ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_EFFECT_DEFAULT, "EffectDefault", wxTRANSLATE("Effects"), xlColor(192, 192, 192), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_EFFECT_SELECTED, "EffectSelected", wxTRANSLATE("Effect Selected"), xlColor(204, 102, 255), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_REFERENCE_EFFECT, "ReferenceEffect", wxTRANSLATE("Reference Effect"), xlColor(255, 0, 255), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_ROW_HEADER, "RowHeader", wxTRANSLATE("RowHeader"), xlColor(212, 208, 200), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID, wxSYS_COLOUR_BTNFACE },
            { ColorManager::ColorNames::COLOR_ROW_HEADER_TEXT, "RowHeaderText", wxTRANSLATE("RowHeader Text"), xlColor(0, 0, 0), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID, wxSYS_COLOUR_BTNTEXT },
            { ColorManager::ColorNames::COLOR_ROW_HEADER_SELECTED, "RowHeaderSelected", wxTRANSLATE("Row Header Selected"), xlColor(130, 178, 207), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_GRID_DASHES, "GridDashes", wxTRANSLATE("Dashed Select"), xlYELLOW, ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_GRIDLINES, "Gridlines", wxTRANSLATE("Gridlines"), xlColor(40, 40, 40), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_LABELS, "Labels", wxTRANSLATE("Labels"), xlColor(255, 255, 204), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_LABEL_OUTLINE, "LabelOutline", wxTRANSLATE("Label Outline"), xlColor(103, 103, 103), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_PHRASES, "Phrases", wxTRANSLATE("Phrases"), xlColor(153, 255, 153), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_WORDS, "Words", wxTRANSLATE("Words"), xlColor(255, 218, 145), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_PHONEMES, "Phonemes", wxTRANSLATE("Phonemes"), xlColor(255, 181, 218), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },

            { ColorManager::ColorNames::COLOR_MODEL_DEFAULT, "ModelDefault", wxTRANSLATE("Model Default"), xlLIGHT_GREY, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_MODEL_SELECTED, "ModelSelected", wxTRANSLATE("Model Selected"), xlYELLOW, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_MODEL_OVERLAP, "ModelOverlap", wxTRANSLATE("Model Overlap"), xlRED, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_MODEL_NOT_ON_CONTROLLER, "ModelNotOnController", wxTRANSLATE("Model Not On Controller"), xlORANGE, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_MODEL_IN_VISUALISER, "ModelInVisualiser", wxTRANSLATE("Model Picked In Visualiser"), xlColor(0, 128, 255), ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_LAYOUT_DASHES, "LayoutDashes", wxTRANSLATE("Dashed Select"), xlYELLOW, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_EFFECT_SELECTED_FIXED, "EffectSelectedFixed", wxTRANSLATE("Fixed Timings"), xlColor(255, 128, 0), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_EFFECT_SELECTED_LOCKED, "EffectSelectedLocked", wxTRANSLATE("Selected Locked Effects"), xlColor(200, 128, 152), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_REFERENCE_EFFECT_LOCKED, "ReferenceEffectLocked", wxTRANSLATE("Locked Reference Effect"), xlColor(255, 0, 127), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_WAVEFORM, "Waveform", wxTRANSLATE("Waveform"), xlColor(130, 178, 207), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_WAVEFORM_BACKGROUND, "WaveformBackground", wxTRANSLATE("Waveform Background"), xlColor(212, 208, 200), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID, wxSYS_COLOUR_BTNFACE },
            { ColorManager::ColorNames::COLOR_WAVEFORM_SELECTED, "WaveformSelected", wxTRANSLATE("Waveform Selected"), xlColor(0, 0, 200, 45), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_WAVEFORM_SELECTEDEFFECT, "WaveformSelectedEffect", wxTRANSLATE("Waveform Selected Effect"), xlORANGE, ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_DISABLED_EFFECT, "DisabledEffect", wxTRANSLATE("Disabled Effects"), xlColor(200, 200, 0), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_LOCKED_EFFECT, "LockedEffect", wxTRANSLATE("Locked Effects"), xlColor(200, 0, 0), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_EFFECT_SELECTED_DISABLED, "EffectSelectedDisabled", wxTRANSLATE("Selected Disabled Effects"), xlColor(200, 200, 64), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },

            { ColorManager::ColorNames::COLOR_REFERENCE_EFFECT_DISABLED, "ReferenceEffectDisabled", wxTRANSLATE("Disabled Reference Effect"), xlColor(255, 255, 127), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_WAVEFORM_MOUSE_MARKER, "WaveformMouseMarker", wxTRANSLATE("Waveform Mouse Marker"), xlColor(0, 0, 255), ColorManager::ColorCategory::COLOR_CAT_EFFECT_GRID },
            { ColorManager::ColorNames::COLOR_TEXT_UNSELECTED, "TextUnselected", wxTRANSLATE("Unselected Text"), xlBLACK, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },
            { ColorManager::ColorNames::COLOR_TEXT_HIGHLIGHTED, "TextHighlighted", wxTRANSLATE("Highlighted Text"), xlBLACK, ColorManager::ColorCategory::COLOR_CAT_LAYOUT_TAB },

            { ColorManager::ColorNames::COLOR_IMPORT_COMPARE_BACKGROUND, "ImportCompareBackground", wxTRANSLATE("Background"), xlBLACK, ColorManager::ColorCategory::COLOR_CAT_IMPORT_COMPARE },
            { ColorManager::ColorNames::COLOR_IMPORT_COMPARE_VENDOR, "ImportCompareVendor", wxTRANSLATE("Vendor Model"), xlYELLOW, ColorManager::ColorCategory::COLOR_CAT_IMPORT_COMPARE },
            { ColorManager::ColorNames::COLOR_IMPORT_COMPARE_LAYOUT, "ImportCompareLayout", wxTRANSLATE("Your Model"), xlColor(0x2C, 0xC0, 0xBB), ColorManager::ColorCategory::COLOR_CAT_IMPORT_COMPARE },
            { ColorManager::ColorNames::COLOR_IMPORT_COMPARE_UNLIT, "ImportCompareUnlit", wxTRANSLATE("Rest of Model"), xlDARK_GREY, ColorManager::ColorCategory::COLOR_CAT_IMPORT_COMPARE }
        };
        std::map<std::string, xlColor> GetColors() { return colors; }
        std::map<std::string, xlColor> GetDefaultColors() { return colors_default; }

    protected:

    private:
        std::map<std::string, xlColor> colors;
        std::map<std::string, xlColor> colors_backup;
        std::map<std::string, xlColor> colors_default;
        std::map<std::string, xlColor> colors_system;
        xLightsFrame* xlights;
        static ColorManager* pInstance;
};
