## Prerequisites

Bridge is built for **Linux** (and works on Windows via **WSL**). You will need:

- A C++20-compatible compiler (`g++` or `clang++`)
- `cmake` (3.16 or newer)
- `make`
- `ncurses` development library
- `git`

### Installing dependencies

**Ubuntu / Debian / WSL:**
```sh
sudo apt update
sudo apt install build-essential cmake libncurses-dev git
```

**Arch Linux:**
```sh
sudo pacman -S base-devel cmake ncurses git
```

**Fedora:**
```sh
sudo dnf install gcc-c++ cmake ncurses-devel git
```

---

## Getting Started

1. Fork this repository on GitHub (click the **Fork** button at the top right).
2. Clone your fork locally:
   ```sh
   git clone https://github.com/<your-username>/bridge.git
   cd bridge
   ```
3. Build the project:
   ```sh
   make build
   ```
   This configures CMake and compiles the binary at `./build/bridge`.

4. Test with two terminals:
   Open two terminal windows in the project folder and run BRIDGE on different ports:
   ```sh
   # Terminal 1
   ./build/bridge 5001

   # Terminal 2
   ./build/bridge 5002
   ```
   Enter a display name in each terminal. Once the peers appear in the sidebar, use <kbd>Up/Down</kbd> arrow keys to select a peer, type a message, <kbd>Enter</kbd> to send.


---

## Project Structure

```text
bridge/
├── CMakeLists.txt          # CMake build configuration (C++20, strict warnings)
├── Makefile                # Convenience wrapper around CMake
├── README.md               # Project overview and usage
└── src/
    ├── main.cpp            # ncurses TUI layout, input thread, render loop
    └── net/
        ├── peer.hpp/.cpp   # Peer class, TCP server/client, message & connection state
        ├── udp.hpp/.cpp    # UDP discovery broadcaster and listener (port 9999)
        └── encryption.hpp/.cpp # XOR message encryption/decryption
```

---

## How to Contribute

1. Pick an issue: Browse the [Issues](../../issues) tab. Comment on the issue to let others know you're working on it.
2. Create a new branch from `main` (avoid committing directly to `main`):
   ```sh
   git checkout -b fix/short-description
   # or for features:
   git checkout -b feat/short-description
   ```
3. Make your changes and test them thoroughly by running multiple `./build/bridge` instances.
4. Verify a clean build:
   `CMakeLists.txt` enables `-Wall -Wextra -Wpedantic`. Make sure `make rebuild` succeeds with **zero compiler warnings**.
5. Commit your changes with a clear message:
   ```sh
   git add <files>
   git commit -m "Fix: explain what you changed and why"
   ```
6. Push to your fork and open a Pull Request against `main`:
   ```sh
   git push origin <your-branch-name>
   ```
   In your PR description, link the issue you're solving (e.g., `Closes #12`) and briefly describe how you tested it.

---

## Guidelines

- Keep changes focused! one bug fix or feature per PR makes reviews easier.
- Match the existing style, stick to standard C++20, clear variable names, and small readable functions.
- Watch out for threads: Networking and TUI input run on separate threads (`Peer::start()` and `input_thread` in `src/main.cpp`). Always protect shared state with the appropriate `std::mutex`.
- Ask questions: Stuck on a socket error or ncurses acting out? Comment on the issue, asking questions is part of open source!
