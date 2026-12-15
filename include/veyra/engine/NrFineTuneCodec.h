#pragma once

#include "veyra/engine/NrFineTuneSettings.h"

#include <istream>
#include <ostream>

namespace veyra::engine {

inline void writeNrFineTune(std::ostream& out, const NrFineTuneSettings& s) {
    out << ' ' << s.enabled << ' ' << s.maxBrighten << ' ' << s.maxDarken
        << ' ' << s.hue << ' ' << s.maxChroma << ' ' << s.shadows << ' '
        << s.midtones << ' ' << s.highlights << ' ' << s.tone << ' '
        << s.texture << ' ' << s.clarity << ' ' << s.radius << ' '
        << s.darkHalo << ' ' << s.brightHalo;
}
inline bool readNrFineTune(std::istream& in, NrFineTuneSettings& settings) {
    NrFineTuneSettings s;
    int enabled = 0;
    if (!(in >> enabled >> s.maxBrighten >> s.maxDarken >> s.hue >> s.maxChroma
          >> s.shadows >> s.midtones >> s.highlights >> s.tone >> s.texture
          >> s.clarity >> s.radius >> s.darkHalo >> s.brightHalo) ||
        enabled < 0 || enabled > 1 || !s.valid()) {
        return false;
    }
    s.enabled = enabled != 0;
    settings = s;
    return true;
}

} // namespace veyra::engine
