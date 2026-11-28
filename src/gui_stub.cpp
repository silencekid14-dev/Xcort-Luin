// Linux console build: gui module stub (no raylib)
#include "gui.h"
#include <stdexcept>

namespace luin {

std::shared_ptr<Module> createGuiModule() {
    auto mod = std::make_shared<Module>();
    mod->name = "gui";
    auto nf = std::make_shared<NativeFunction>();
    nf->name = "unavailable";
    nf->fn = [](std::vector<Value>&) -> Value {
        throw std::runtime_error("gui module requires raylib; this is a console-only Linux build");
    };
    mod->members["init"] = nf;
    return mod;
}

} // namespace luin
