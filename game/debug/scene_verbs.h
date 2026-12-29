// scene_verbs.h — debug verbs that bring a scene into play and say what is up, so a check needs no buttons and no
// timing.
#pragma once

#include "title_debug_menu.h"

#include <string>

class Core;

namespace c12 {

class SceneVerbs {
public:
  static std::string skip(Core &core);
  static std::string state(Core &core);
  static std::string place(Core &core, const psx::game::DebugValues &values);
  static std::string gun(Core &core);
  static std::string look(Core &core, const psx::game::DebugValues &values);
};

} // namespace c12
