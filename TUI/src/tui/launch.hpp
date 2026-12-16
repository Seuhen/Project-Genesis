#ifndef GENESIS_TUI_LAUNCH_HPP
#define GENESIS_TUI_LAUNCH_HPP

namespace genesis::tui {

// Starts the FTXUI edition. The caller has already routed classic-mode requests
// to the dependency-free terminal frontend.
int launch(int argc, char* argv[]);

} // namespace genesis::tui

#endif
