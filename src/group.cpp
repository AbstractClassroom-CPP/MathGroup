#include <mathgroup/group.hpp>

// The library is currently header-only; this TU exists to produce a concrete library target that can be installed/linked.
// Emit a small symbol so static archive tools don't warn about an empty table of contents.
extern "C" int mathgroup_link_anchor() {
	return 0;
}


